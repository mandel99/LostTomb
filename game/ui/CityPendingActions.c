#include "ui/CityPendingActions.h"
#include "ui/WindowIds.h"

#include "building/KingdomAccess.h"
#include "ui/WindowLayoutKey.h"

#include <stddef.h>
#include <string.h>
#include "military/FormationIds.h"
#include "ui/MessageIds.h"
#include "building/BuildMenuIds.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(CityProblemFormation) == 0x90 &&
    offsetof(CityProblemFormation, x) == 0x2e &&
    offsetof(CityProblemFormation, flag42) == 0x42 &&
    offsetof(CityProblemFormation, flag69) == 0x69 &&
    offsetof(CityProblemFormation, problemKey) == 0x88,
    "Native problem-group formation overlay");
_Static_assert(sizeof(MenuMessageRecord) == 48 &&
    offsetof(MenuMessageRecord, kind) == 8 &&
    offsetof(MenuMessageRecord, message) == 10 &&
    offsetof(MenuMessageRecord, sequence) == 12,
    "Native sorted message fields");

static int32_t SignedBits(uint32_t bits)
{ return bits <= INT32_MAX ? (int32_t)bits :
    (int32_t)((int64_t)bits - INT64_C(0x100000000)); }
static int32_t Add(int32_t a, int32_t b)
{ return SignedBits((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return SignedBits((uint32_t)a - (uint32_t)b); }

uint32_t CityProblemGroupTile(const CityPendingMessageContext *c,
    int32_t key)
{
    for (int32_t id = 1; id < 50; ++id) {
        const CityProblemFormation *f = &c->formations[id];
        if (f->state == FormationStateInUse && f->flag42 == 0 && f->flag69 == 0 &&
            f->problemKey == key) {
            const uint32_t tile = (uint32_t)*c->gridOrigin +
                (uint32_t)(int32_t)f->x + (uint32_t)(int32_t)f->y * 228u;
            return f->x > 0 || f->y > 0 ? tile : 0;
        }
    }
    return 0;
}

void CityMessagesSort(const CityPendingMessageContext *c)
{
    int32_t key = -1;
    if (*c->selectedMessage >= 0)
        key = c->messages[*c->selectedMessage].sequence;
    for (int32_t pass = 1000; pass != 0; --pass) {
        for (int32_t index = 0; index < 999; ++index) {
            MenuMessageRecord *a = &c->messages[index];
            MenuMessageRecord *b = &c->messages[index + 1];
            if (a->message == 0) {
                if (b->message == 0) continue;
            } else {
                if (a->sequence >= b->sequence || b->message == 0) continue;
            }
            memcpy(c->swap, a, sizeof(*a));
            memcpy(a, b, sizeof(*a));
            memcpy(b, c->swap, sizeof(*a));
        }
    }
    *c->messageCount = 0;
    *c->scrollLimit = 0;
    int32_t count = 0;
    for (int32_t index = 0; index < 1000; ++index)
        if (c->messages[index].message != 0) ++count;
    *c->messageCount = count;
    if (count > 10) *c->scrollLimit = count - 10;
    else *c->scrollIndex = 0;
    if (key < 0) return;
    for (int32_t index = 0; index < 1000; ++index) {
        if (c->messages[index].sequence == key) {
            *c->selectedMessage = index;
            return;
        }
    }
}

void CityMessageListOpen(const CityPendingMessageContext *c)
{
    CityMessagesSort(c);
    *c->currentWindow = WindowMessageList;
    *c->redraw = 1;
}

void CitySidebarMessages(const CityPendingMessageContext *c)
{ CityMessageListOpen(c); }

/* 0x004E2160: scroll buttons 005C8118 (parameter 0) and 005C8140 (1). */
void CityMessageListScroll(const CityPendingMessageContext *c)
{
    const uint32_t direction = *c->buttonParameter;
    if (direction == WalkerDirectionTop) {
        if (*c->scrollIndex > 0) *c->scrollIndex = Sub(*c->scrollIndex, 1);
    } else if (direction == 1 && *c->scrollIndex < *c->scrollLimit) {
        *c->scrollIndex = Add(*c->scrollIndex, 1);
    }
    *c->thumbDragged = 0;
    *c->redraw = 1;
}

/* 0x004E21B0: help button 005C7E98 shows message 0x22 through 0x004C5BF0(0x22,0,0). */
void CityMessageListHelp(const CityPendingMessageContext *c)
{
    CityMessageDialogShow(c->queue, 0x22, 0);
    *c->redraw = 1;
}

/* 0x004E21D0: left click on a row of 005C4830 opens it in window 5. */
void CityMessageListOpenRow(const CityPendingMessageContext *c)
{
    const CityMessageQueueContext *const q = c->queue;
    const int32_t index = Add(*c->scrollIndex, (int32_t)*c->buttonParameter);
    *c->listSelected = index;
    *c->selectedMessage = index;
    if (index >= *c->messageCount) return;
    MenuMessageRecord *const record = &c->messages[index];
    record->read = 1;
    *q->year = record->kind;
    *q->month = record->source;
    *q->first = record->first;
    *q->second = record->second;
    *q->currentMessage = record->message;
    CityMessageSetCategory((uint32_t)*q->currentMessage, q->category);
    const uint8_t templated = c->messages[*c->listSelected].templateId >= 0;
    CityMessageDialogShow(q, *q->currentMessage, templated);
}

/* Shared tail of 0x004E2290/0x004E2300 after the sort 0x004E1640. */
static void MessageListSettle(const CityPendingMessageContext *c,
    uint8_t toLast)
{
    CityMessagesSort(c);
    if (*c->scrollIndex >= *c->scrollLimit)
        *c->scrollIndex = toLast ? Sub(*c->scrollLimit, 1) :
            Sub(*c->scrollIndex, 1);
    if (*c->scrollIndex < 0) *c->scrollIndex = 0;
    *c->redraw = 1;
}

/* 0x004E2290: button 005C4810 deletes every read message whose layout
   subtype is not 4. The native pointer loop ends before record 999. */
void CityMessageListDeleteRead(const CityPendingMessageContext *c)
{
    for (int32_t index = 0; index < 999; ++index) {
        MenuMessageRecord *const record = &c->messages[index];
        if (record->message != 0 && record->read != 0 &&
            c->layouts[record->message].subtype != MessageSubtypeTutorial)
            record->message = 0;
    }
    MessageListSettle(c, 1);
}

/* 0x004E2300: right click on a row of 005C4830 deletes it. */
void CityMessageListDeleteRow(const CityPendingMessageContext *c)
{
    const int32_t index = Add(*c->scrollIndex, (int32_t)*c->buttonParameter);
    *c->listSelected = index;
    if (index >= *c->messageCount) return;
    c->messages[index].message = 0;
    MessageListSettle(c, 0);
}

static uint8_t ProblemEligible(const CityPendingMessageContext *c,
    const MenuMessageRecord *record, int32_t *category)
{
    if (record->message == 0 || record->kind <
        SignedBits((uint32_t)*c->currentYear - 1u)) return 0;
    *category = c->layouts[record->message].subtype;
    if (*category == 1) return 1;
    if (*category != 7) return 0;
    if (SignedBits(CityProblemGroupTile(c,
        SignedBits(record->first))) > 0) return 1;
    return SignedBits(record->second) > 0;
}

void CityProblemLocate(const CityPendingMessageContext *c)
{
    int32_t category;
    CityMessagesSort(c);
    *c->problemCount = 0;
    for (int32_t index = 0; index < 999; ++index) {
        if (ProblemEligible(c, &c->messages[index], &category))
            *c->problemCount += 1u;
    }
    if (SignedBits(*c->problemCount) <= 0) {
        *c->problemIndex = 0;
        return;
    }
    if (SignedBits(*c->problemIndex) >= SignedBits(*c->problemCount))
        *c->problemIndex = 0;
    uint32_t seen = 0;
    for (int32_t index = 0; index < 999; ++index) {
        const MenuMessageRecord *record = &c->messages[index];
        if (!ProblemEligible(c, record, &category)) continue;
        const uint32_t problem = *c->problemIndex;
        ++seen;
        if (SignedBits(problem) >= SignedBits(seen)) continue;
        uint32_t tile = record->second;
        *c->problemIndex = problem + 1u;
        if (category == 7) {
            tile = CityProblemGroupTile(c, SignedBits(record->first));
            if (SignedBits(tile) <= 0) {
                tile = record->second;
                if (SignedBits(tile) <= 0) continue;
            }
        }
        CityViewFocusTile(c->view, SignedBits(tile),
            c->focusX, c->focusY);
        *c->currentWindow = WindowCity;
        *c->redraw = 1;
        return;
    }
}

void CitySidebarProblem(const CityPendingMessageContext *c)
{
    if (*c->buttonParameter == 0) return;
    const uint32_t now = c->clock->timeGetTime(c->clock->userData);
    if (SignedBits(now - *c->lastProblemClock) > 3000)
        *c->problemIndex = 0;
    *c->lastProblemClock = now;
    CityProblemLocate(c);
    *c->redraw = 1;
}

void CityLabelDrawAnimatedUi(const CityBuildPopupDrawContext *c,
    int32_t id, int32_t x, int32_t y, int32_t widthBlocks,
    int32_t force, int32_t type, int32_t originX, int32_t originY)
{
    const UiLayoutContext *layout = c->text->layout;
    if (layout->state->initialized == 0) UiLayoutInitialize(layout);
    const int32_t keyX = Sub(x, originX), keyY = Sub(y, originY);
    const int32_t key = UiLayoutWindowKey(*c->windowId,
        *c->windowSevenLayoutBase);
    UiLayoutNode *node = UiLayoutFind(layout->state->entries,
        3, key, keyX, keyY);
    int32_t baseX = keyX, baseY = keyY;
    if (node != NULL) {
        widthBlocks = node->values08[2];
        baseX = node->values08[0];
        baseY = node->values08[1];
    }
    const int32_t screenX = Add(originX, baseX);
    const int32_t screenY = Add(originY, baseY);
    const int32_t width = SignedBits((uint32_t)widthBlocks * 16u);
    LayoutHighlightState *highlight = c->text->highlight;
    if (highlight->editMode == 3 && screenX < highlight->mouseX &&
        highlight->mouseX < Add(screenX, width) &&
        screenY < highlight->mouseY && highlight->mouseY < Add(screenY, 24)) {
        highlight->clearHighlight(highlight->userData);
        highlight->markedWidth = widthBlocks;
        highlight->markedHeight = 24;
        highlight->markedKeyX = keyX;
        highlight->markedKeyY = keyY;
        highlight->markedX = baseX;
        highlight->markedY = baseY;
        highlight->drawBorder(highlight->userData, 1, screenX, screenY,
            width, 24, UINT32_C(0xFFFF));
        highlight->drawBorder(highlight->userData, 0, screenX, screenY,
            width, 24, UINT32_C(0xFFFF));
    }
    /* No label renderer bound: the strip is skipped and the row text still draws. */
    if (c->labels != NULL)
        LabelDrawAnimated(c->labels, id, screenX, screenY,
            widthBlocks, force, type);
    else if (c->skipReasons != NULL) *c->skipReasons |= PopupSkipLabel;
}

static int32_t BrushOffset(int32_t category)
{
    switch (category) {
        case MenuBrushSize: return -1;
        case MenuEntryExit: return 4;
        case MenuElevation: return 6;
        case MenuRiverEntryExit: return 17;
        case MenuNatives: return 19;
        case MenuAnimalPoints: return 22;
        case MenuWaterTerrain: return 34;
        default: return INT32_MAX;
    }
}

static void PopupLabel(const CityBuildPopupDrawContext *c,
    int32_t x, int32_t y, int32_t width, int32_t type)
{
    CityLabelDrawAnimatedUi(c, 6, x, y, width, 1, type,
        *c->originX, *c->originY);
}

static void PopupText(const CityBuildPopupDrawContext *c,
    const BitmapFont *font, int32_t fontId, uint16_t color,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width)
{
    UiTextDrawCenteredLanguage(c->text, font, group, entry, x, y,
        width, fontId, color, *c->originX, *c->originY);
}

int32_t CityBuildPopupDrawForeground(
    const CityBuildPopupDrawContext *c)
{
    int32_t drawn = 0;
    /* Shared members every row needs. Missing ones leave the popup empty
       (the host logs the unbound names once). */
    if (c->menu == NULL || c->text == NULL || c->originX == NULL ||
        c->originY == NULL || c->count == NULL || c->yOffset == NULL ||
        c->collapsed == NULL || c->collapsedX == NULL || c->expandedX == NULL ||
        c->focusedButton == NULL || c->windowId == NULL ||
        c->windowSevenLayoutBase == NULL || c->text->layout == NULL) {
        if (c->skipReasons != NULL) *c->skipReasons |= PopupSkipShared;
        return 0;
    }
    int32_t width = *c->collapsed == 1 ? *c->collapsedX : *c->expandedX;
    if (*c->menu->editorActive == 1) width = *c->expandedX;
    int32_t item = -1;
    for (int32_t row = 0; row < *c->count; ++row) {
        item = CityBuildMenuNextItem(c->menu,
            *c->menu->selectedCategory, item);
        const uint8_t focused = (uint8_t)(*c->focusedButton == row + 1);
        const int32_t type = focused ? 1 : 2;
        const uint16_t color = (uint16_t)(focused ?
            UINT32_C(0xFAC1) : UINT32_C(0x3EFA));
        const int32_t fontId = focused ?
            (c->focusedFontId ? *c->focusedFontId : 0) :
            (c->normalFontId ? *c->normalFontId : 0);
        const BitmapFont *font = focused ? c->focusedFont : c->normalFont;
        /* An unbound font skips the row; the label strip is drawn with its text. */
        if (font == NULL || (focused ? c->focusedFontId : c->normalFontId) == NULL) {
            if (c->skipReasons != NULL) *c->skipReasons |= PopupSkipFont;
            continue;
        }
        const int32_t group = *c->menu->selectedCategory;
        const int32_t y = Add(*c->yOffset, row * 24);
        int32_t building = c->menu->types[group * 30 + item];
        const int32_t brush = BrushOffset(group);
        if (brush != INT32_MAX || group == MenuInvasionPoints || group == MenuPredatorPoints) {
            int32_t text, textGroup = 48;
            if (brush != INT32_MAX) text = Add(building, brush);
            else if (group == MenuInvasionPoints) text = Add(building, building <= 8 ? 9 : 39);
            else {
                textGroup = 64;
                if (c->climate == NULL) {
                    if (c->skipReasons != NULL) *c->skipReasons |= PopupSkipClimate;
                    continue;
                }
                if (row != 0) text = Add(*c->climate, 102);
                else {
                    const uint8_t climate = (uint8_t)*c->climate;
                    text = climate == 2 ? 83 : climate == 1 ? 82 : 84;
                }
            }
            PopupLabel(c, Add(width, -170), Add(y, 110), 10, type);
            PopupText(c, font, fontId, color, textGroup, text,
                Add(width, -170), Add(y, 113), 160);
        } else if (group == MenuMonuments) {
            if (c->goalDefinitionIds == NULL || c->menu->supply == NULL) {
                if (c->skipReasons != NULL)
                    *c->skipReasons |= c->goalDefinitionIds == NULL ?
                        PopupSkipGoals : PopupSkipSupply;
                continue;
            }
            const int32_t monument = c->goalDefinitionIds[building - 1];
            const ScenarioPlayerRuntime *player =
                &c->menu->supply->players[*c->menu->supply->currentPlayer];
            if (((item == 1 || item == 2) &&
                monument == c->goalDefinitionIds[0] &&
                player->monumentDefinitionIds[0] == 0) ||
                (item == 2 && monument == c->goalDefinitionIds[1] &&
                player->monumentDefinitionIds[1] == 0) || monument == 0)
                continue;
            PopupLabel(c, Add(width, -298), Add(y, 110), 18, type);
            PopupText(c, font, fontId, color, 198, monument,
                Add(width, -266), Add(y, 113), 176);
        } else {
            const UiLayoutState *layout = c->text->layout->state;
            int32_t labelWidth = UiLayoutLabelWidth(layout->labelWidth);
            PopupLabel(c, Add(Sub(width, labelWidth), -97), Add(y, 110),
                Add(layout->labelColumns, 7), type);
            building = c->menu->types[*c->menu->selectedCategory * 30 + item];
            labelWidth = UiLayoutLabelWidth(layout->labelWidth);
            if (*c->menu->selectedCategory == MenuComplexUpgrades) {
                if (c->menu->supply == NULL || c->menu->monuments == NULL) {
                    if (c->skipReasons != NULL) *c->skipReasons |= PopupSkipSupply;
                    continue;
                }
                const ScenarioPlayerRuntime *player =
                    &c->menu->supply->players[*c->menu->supply->currentPlayer];
                const int32_t complex = c->menu->monuments->demand->complex->
                    buildings[player->templeComplexBuildingId].buildingType;
                PopupText(c, font, fontId, color, 189,
                    Add(item, (complex - 65) * 2),
                    Add(Sub(width, labelWidth), -97), Add(y, 113), 176);
            } else PopupText(c, font, fontId, color, 28, building,
                Add(Sub(width, labelWidth), -89), Add(y, 113), 176);
            if (building == 7) building = 90;
            if (c->models == NULL && c->skipReasons != NULL) *c->skipReasons |= PopupSkipModels;
            if (c->models != NULL && c->moneyPostfix == NULL && c->skipReasons != NULL &&
                building != 57 && c->models[building].cost != 0)
                *c->skipReasons |= PopupSkipPostfix;
            if (c->models != NULL && c->moneyPostfix != NULL &&
                building != 57 && c->models[building].cost != 0)
                UiTextDrawNumber(c->text, font, c->models[building].cost,
                    '@', c->moneyPostfix, Add(width, -82), Add(y, 114), fontId,
                    0, *c->originX, *c->originY);
        }
        ++drawn;
    }
    return drawn;
}

void CityBuildPopupDrawBackground(
    const CityPendingBackgroundContext *c)
{
    SidebarDrawBackground(c->sidebar, c->sidebarOperations);
    CityRenderCurrentView(c->city);
    if (*c->redraw >= 2 && c->popup != NULL && c->popup->menuAnimation != NULL) {
        *c->popup->menuAnimation = 0;
        CityBuildPopupDrawForeground(c->popup);
    }
}

uint8_t CityPendingDrawBackground(
    const CityPendingBackgroundContext *c, int32_t force)
{
    if (force != 0) *c->redraw = 1;
    else if (*c->redraw == 0) return 1;
    const uint32_t window = *c->modalActive != 0 ?
        *c->modalReturnWindow : *c->currentWindow;
    if (window == WindowCity)
        SidebarDrawBackground(c->sidebar, c->sidebarOperations);
    else if (window == WindowCityBuildMenu) CityBuildPopupDrawBackground(c);
    else if (window != WindowCitySidebarSlide && window != WindowCityAlternate) return 0;
    *c->redraw = 0;
    return 1;
}

static void SlideClip(const CitySidebarSlideContext *c, int32_t right)
{
    /* These are the image/primitive views of the same native D3B558 owner. */
    c->images->clip->clipXMax = right;
    c->graphics->clipX1 = right;
}

static void SlideButtons(const CitySidebarSlideContext *c,
    const CityInputImageTable *table, int32_t x, int32_t count)
{
    ImageButtonsDraw(x, 30, table->records, count, c->buttonDraw);
}

uint8_t CitySidebarSlide(const CitySidebarSlideContext *c)
{
    const int32_t duration = *c->frameDuration;
    const uint32_t increment = duration <= 24 ? 1u : duration <= 60 ? 2u :
        duration <= 96 ? 3u : 4u;
    const uint32_t step = *c->step + increment;
    *c->step = step;
    if (SignedBits(step) >= 47) {
        if (*c->collapsed == 0) {
            CityViewSetViewportWithoutSidebar(c->view);
            *c->collapsed = 1;
        } else {
            CityViewSetViewportWithSidebar(c->view);
            *c->collapsed = 0;
        }
        *c->currentWindow = WindowCity;
        CityViewCheckCameraBoundaries(c->view);
        if (c->screenBackground != NULL) {
            ScreenBackgroundDispatch(c->screenBackground, 1);
            return 1;
        }
        return CityPendingDrawBackground(c->background, 1);
    }
    const int32_t offset = c->offsets[*c->collapsed == 1 ? 47u - step : step];
    CityRenderCurrentView(c->city);
    if (*c->screenWidth == 1024) SlideClip(c, 1000);
    else if (*c->screenWidth == 800) SlideClip(c, 760);
    *c->uiRedraw = 1;
    (void)ImageDraw(c->images, Add(*c->gameImageBase, 1),
        *c->collapsedX, 30);
    SlideButtons(c, &c->buttons->collapsedBuild, *c->collapsedX, 12);
    SlideButtons(c, &c->buttons->collapsedExpand, *c->collapsedX, 1);
    const int32_t x = Add(*c->expandedX, offset);
    (void)ImageDraw(c->images, *c->gameImageBase, x, 30);
    SlideButtons(c, &c->buttons->expandedBuild, x, 16);
    SlideButtons(c, &c->buttons->expandedExtra, x, 2);
    SlideButtons(c, &c->buttons->expandedTop, x, 2);
    SidebarDrawCaption(c->content, 1, Add(x, 11));
    SidebarDrawCategory(c->content, 1, Add(x, 11));
    const int32_t amount = Add(Sub(offset > 8 ? 8 : offset, offset), 145);
    GraphicsFillRect(c->graphics, Add(x, 8), 59, amount, 111, 0);
    int32_t image;
    if (*c->screenWidth == 1024) {
        (void)ImageDraw(c->images, Add(*c->gameImageBase, 5),
            *c->collapsedX, 480);
        image = Add(*c->gameImageBase, 4);
    } else if (*c->screenWidth == 800) {
        (void)ImageDraw(c->images, Add(*c->gameImageBase, 7),
            *c->collapsedX, 480);
        image = Add(*c->gameImageBase, 6);
    } else {
        SlideClip(c, *c->screenWidth);
        return 1;
    }
    (void)ImageDraw(c->images, image, x, 480);
    SlideClip(c, *c->screenWidth);
    return 1;
}

void CitySidebarSlideInput(const CityIngameDispatchContext *c)
{
    if (*c->currentWindow != WindowCitySidebarSlide) return;
    *c->keyboardField = 0;
    *c->imageFocus = 0;
    *c->arrowFocus = 0;
    *c->menuFocus = 0;
    *c->uiMouseX = *c->frame->mouseX;
    *c->uiMouseY = *c->frame->mouseY;
    if (*c->mouseDragState == 2) {
        *c->mouseDragState = 0;
        *c->redraw = 1;
    }
    CameraScrollApply(c->scroll,
        CameraScrollDirection(c->scrollInput));
}
