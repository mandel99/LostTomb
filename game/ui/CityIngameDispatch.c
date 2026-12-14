#include "ui/CityIngameDispatch.h"
#include "population/HouseFreezeIds.h"
#include "building/FerryLinkIds.h"
#include "rendering/OverlayIds.h"
#include "building/BuildingTypeIds.h"
#include "ui/WindowIds.h"

#include "building/KingdomAccess.h"
#include "core/StaticObjects.h"
#include "monuments/Definitions.h"
#include "scenario/DefinitionCounts.h"
#include "ui/WindowLayoutKey.h"

#include <stddef.h>

static int32_t SignedBits(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(0x100000000));
}

static int32_t Add(int32_t a, int32_t b)
{
    return SignedBits((uint32_t)a + (uint32_t)b);
}

static uint8_t TutorialUnlocked(const BuildMenuContext *c)
{
    return MissionIsUnlocked(c->settings->missionId,
        c->finalMissionId, c->tutorialFlags[13]);
}

/* Native 403F10: retain the separate category argument and live selected
   category. The religion branch reads both in the original executable. */
int32_t CityBuildMenuNextItem(BuildMenuContext *c,
    int32_t category, int32_t previous)
{
    uint32_t row = (uint32_t)previous + 1u;
    uint32_t phase = row + 1u;

    if (SignedBits(row) >= BuildMenuItems) return 0;
    do {
        const uint32_t index = (uint32_t)category * 30u + row;
        const int32_t kind = c->types[index];
        const ScenarioPlayerRuntime *player;

        if (kind <= 0) return 0;
        switch (category) {
            case 6:
                if (kind == 0x30) {
                    if (TutorialUnlocked(c)) {
                        player = &c->supply->players[*c->supply->currentPlayer];
                        if (NativeThreeNonzeroCount004f5020(
                            player->monumentDefinitionIds) <
                            ScenarioGoalTextCount(c->goalTextIds))
                            return SignedBits(row);
                    }
                } else {
                    const uint32_t other =
                        (uint32_t)*c->selectedCategory * 30u + row;
                    if (c->types[other] != 0x61) {
                        if (c->enabled[index] != 0) return SignedBits(row);
                    } else {
                        player = &c->supply->players[*c->supply->currentPlayer];
                        if (player->templeComplexEnabled == 0) {
                            if (c->enabled[other] != 0) return SignedBits(row);
                        } else {
                            const BuildingTypeRecord *buildings =
                                c->monuments->demand->complex->buildings;
                            if (!TempleUpgradePresent(buildings,
                                player->templeComplexBuildingId, 1))
                                return SignedBits(row);
                            player = &c->supply->players[
                                *c->supply->currentPlayer];
                            if (!TempleUpgradePresent(buildings,
                                player->templeComplexBuildingId, 2))
                                return SignedBits(row);
                        }
                    }
                }
                break;
            case 10:
                if (kind != 4) {
                    if (c->enabled[index] != 0) return SignedBits(row);
                } else if (TutorialUnlocked(c)) {
                    if (MonumentGuildIsRequired(c->monuments, 0xb3))
                        return SignedBits(row);
                    if (MonumentGuildIsRequired(c->monuments, 0xb2))
                        return SignedBits(row);
                    if (MonumentGuildIsRequired(c->monuments, 0xb1))
                        return SignedBits(row);
                }
                break;
            case 0x16:
                if (TutorialUnlocked(c) &&
                    MonumentGuildIsRequired(c->monuments, kind))
                    return SignedBits(row);
                break;
            case 0x1c:
                if (TutorialUnlocked(c)) {
                    player = &c->supply->players[*c->supply->currentPlayer];
                    if (player->monumentDefinitionIds[row] == 0)
                        return SignedBits(row);
                }
                break;
            case 0x24:
                player = &c->supply->players[*c->supply->currentPlayer];
                if (!TempleUpgradePresent(
                    c->monuments->demand->complex->buildings,
                    player->templeComplexBuildingId, phase))
                    return SignedBits(row);
                break;
            default:
                if (c->enabled[index] != 0) return SignedBits(row);
                break;
        }
        ++row;
        ++phase;
    } while (SignedBits(phase) < 31);
    return 0;
}

static void ResetDrag(const CityBuildSelectionContext *c)
{
    const ConstructionInputContext *input = c->construction;
    *input->dragStarted = 0;
    *input->startX = 0;
    *input->endX = 0;
    *input->startY = 0;
    *input->endY = 0;
    *input->redraw = 1;
}

static void SelectEditorPair(const CityBuildSelectionContext *c,
    int32_t category, int32_t tool)
{
    *c->editorCategory = category;
    *c->construction->tool = tool;
}

static void ResizePopup(const CityBuildSelectionContext *c)
{
    /* The count is at most BuildMenuItems; the size table holds
       BuildPopupRows entries, so the native indexes it unchecked. */
    const int32_t count = BuildMenuCountItems(c->menu);
    *c->popupCount = count;
    *c->popupYOffset = c->popupSizes[count].yOffset;
    *c->popupWidth = c->popupSizes[count].width;
}

/* Native 403D70. Categories 1,2,3 bypass the popup and select item 1. */
void CitySidebarBuildClick(const CityBuildSelectionContext *c)
{
    const ConstructionInputContext *input = c->construction;
    if (*input->currentWindow == WindowCityBuildMenu && *c->menu->editorActive == 1) return;
    *input->currentWindow = WindowCityBuildMenu;
    *c->menu->selectedCategory = SignedBits(*c->buttonParameter);
    if (*c->buttonParameter == 1 && *c->housesFrozen == HousesFrozen)
        *c->menu->selectedCategory = 13;
    ResizePopup(c);
    const int32_t category = *c->menu->selectedCategory;
    if (category == 2 || category == 3 || category == 1) {
        *c->buttonParameter = 1;
        /* setType needs the construction owners; without them the popup still opens. */
        if (c->requirements != NULL) CityBuildMenuSetType(c);
    }
    *input->redraw = 1;
}

/* Native 405200. Existing complete ToolSelector C is normalized without
   retaining its absolute-address macros or its native callback tokens. */
void CityBuildMenuSetType(const CityBuildSelectionContext *c)
{
    const ConstructionInputContext *input = c->construction;
    ConstructionRequirements *r = c->requirements;
    int32_t category, selection, tool;

    if (*input->ferryState == FerryLinkFirstPlaced)
        ConstructionFerryCancel(input->ferryState,
            input->buildings, *input->ferryFirstBuilding);
    if (*input->ferryState == FerryLinkExistingFirst)
        *input->ferryState = FerryLinkNone;
    category = *c->menu->selectedCategory;
    r->floodplainCount = 0;
    r->road = 0;
    r->wall = 0;
    r->water10004 = 0;
    r->forest = 0;
    r->terrain10800 = 0;
    r->water40000 = 0;
    *c->terrainRule = NULL;
    *c->selectionTick = (uint32_t)*c->currentTick;
    *c->variation = 0;
    *c->selectedCell = 0;
    *c->anchorCell = 0;
    *c->selectionLocked = 0;
    selection = SignedBits(*c->buttonParameter);

    switch (category) {
        case 0x0e:
            *input->currentWindow = WindowCity;
            *c->editorBrushSize = Add(selection, -1);
            ResetDrag(c);
            return;
        case 0x25:
            *input->currentWindow = WindowCity;
            *c->editorAnimal = (int16_t)((uint32_t)selection - 1u);
            ResetDrag(c);
            return;
        case 0x1b:
            switch (selection) {
                case 1: SelectEditorPair(c, 2, 0x76); break;
                case 2: SelectEditorPair(c, 0x1a, 0x86); break;
                case 3: SelectEditorPair(c, 0x1d, 0xc5); break;
                case 4: SelectEditorPair(c, 0x1b, 8); break;
            }
            *input->currentWindow = WindowCity;
            ResetDrag(c);
            return;
        case 0x0f:
            *input->currentWindow = WindowCity;
            *c->editorEntryPoint = selection;
            if (selection == 1) SelectEditorPair(c, 0x0f, 0x7f);
            else if (selection == 2) SelectEditorPair(c, 0x10, 0x80);
            ResetDrag(c);
            return;
        case 0x12:
            *input->currentWindow = WindowCity;
            if (selection == 1) SelectEditorPair(c, 0x12, 0x82);
            else if (selection == 2) SelectEditorPair(c, 0x13, 0x83);
            ResetDrag(c);
            return;
        case 0x13:
            *input->currentWindow = WindowCity;
            if (selection == 1) SelectEditorPair(c, 0x15, 0x58);
            else if (selection == 2) SelectEditorPair(c, 0x16, 0x59);
            else if (selection == 3) SelectEditorPair(c, 0x17, 0x5d);
            ResetDrag(c);
            return;
        case 0x1a:
            if (selection <= 8) {
                SelectEditorPair(c, 0x18, 0x84);
                *c->editorSpecialPoint = selection;
            } else if (selection <= 12) {
                SelectEditorPair(c, 0x19, 0x85);
                *c->editorRiverPoint = Add(selection, -8);
            } else if (selection <= 16) {
                SelectEditorPair(c, 0x1c, 0x8b);
                *c->editorRiverPoint = Add(selection, -12);
            } else {
                SelectEditorPair(c, 0x1f, 0xd6);
                *c->editorOtherPoint = Add(selection, -16);
            }
            *input->currentWindow = WindowCity;
            ResetDrag(c);
            return;
        case 0x11:
            SelectEditorPair(c, 0x0d, 0x7e);
            *c->editorInvasionPoint = selection;
            *input->currentWindow = WindowCity;
            ResetDrag(c);
            return;
        case 0x10:
            *input->currentWindow = WindowCity;
            if (selection == 1) SelectEditorPair(c, 0x0b, 0x7b);
            else if (selection == 2) SelectEditorPair(c, 0x0c, 0x7c);
            else if (selection == 3) SelectEditorPair(c, 9, 0x81);
            ResetDrag(c);
            return;
        case 0:
            *input->currentWindow = WindowCity;
            tool = c->menu->types[(uint32_t)selection - 1u];
            *input->tool = tool;
            *c->editorCategory = tool == 0xc6 ? 0x1e : tool == 0xdf ? 0x21 : 5;
            ResetDrag(c);
            return;
        case 0x1c: {
            const MonumentDefinition *definition =
                &monumentDefinitions[
                    c->goalDefinitionIds[(uint32_t)selection - 1u]];
            if (definition->kind == MonumentKindPyramid) {
                tool = 0xb7;
                *input->tool = tool;
                *c->obeliskSize = definition->size;
                goto ordinaryFlags;
            }
            if (definition->subkind == MonumentSphinx) {
                const uint16_t saved = c->cities[
                    *c->menu->supply->currentPlayer].sphinxStage;
                *input->tool = 0xd2;
                c->cities[*c->menu->supply->currentPlayer].sphinxStage = 1;
                SphinxLoadStageLibraries(c->spriteLibraries,
                    (int16_t)c->cities[
                        *c->menu->supply->currentPlayer].sphinxStage,
                    c->sphinxStageLibraryNames, c->sphinxFixedLibraryName);
                c->cities[*c->menu->supply->currentPlayer].sphinxStage = saved;
                tool = *input->tool;
                goto classify;
            }
            switch (definition->subkind) {
                case 3: tool = 0xd5; break;
                case 6: tool = 0xe1; break;
                case 14: tool = 0xe6; break;
                case 7: tool = 0xe3; break;
                case 10: tool = 0xe5; break;
                case 11: tool = 0xea; break;
                case 12: tool = 0xeb; break;
                case 13: tool = 0xec; break;
                case 5: tool = 0xe4; break;
                case 4: tool = 0xde; break;
                case 2:
                    tool = Add(definition->size, 0xcf);
                    *c->pyramidChoice = selection;
                    *input->tool = tool;
                    goto classify;
                default:
                    tool = *input->tool;
                    goto classify;
            }
            *input->tool = tool;
            goto ordinaryFlags;
        }
        default:
            tool = c->menu->types[(uint32_t)category * 30u +
                (uint32_t)selection - 1u];
            *input->tool = tool;
            break;
    }

classify:
    {
        int32_t submenu = -1;
        switch (tool) {
            case 2: submenu = 0x14; break;
            case 3: submenu = 0x15; break;
            case 4: submenu = 0x16; break;
            case 0x30: submenu = 0x1c; break;
            case 0x34: submenu = 0x22; break;
            case 0x5b: submenu = 0x23; break;
            case 0xae: submenu = 0x1e; break;
            case 0xaf: submenu = 0x1f; break;
            case 0xb0: submenu = 0x20; break;
            case 0x60: submenu = 0x17; break;
            case 0x61: {
                const ScenarioPlayerRuntime *player =
                    &c->menu->supply->players[*c->menu->supply->currentPlayer];
                submenu = player->templeComplexEnabled != 0 ? 0x24 : 0x18;
                break;
            }
            case 0x96: submenu = 0x1d; break;
            case 0x39: submenu = 0x19; break;
        }
        if (submenu != -1) {
            *c->menu->selectedCategory = submenu;
            ResizePopup(c);
            *input->tool = 0;
            ResetDrag(c);
            return;
        }
    }
    switch (tool) {
        case 0x66: case 0x64: case 0x67: case 0x68: case 0x65:
        case 0xe0: case 0x69: case 0xc4:
            r->terrain10800 = 1;
            goto selected;
        case 0xc2:
            r->terrain10800 = 0;
            goto selected;
        case 0x6a:
            *c->terrainRule = ConstructionTerrainRule00405b80;
            goto selected;
        case 0xdd: case 0x6b: case 0xd8: case 0xa2:
            *c->terrainRule = ConstructionTerrainRule00405b60;
            goto selected;
        case 0xa1: case 0xd9:
            *c->terrainRule = ConstructionTerrainRule00405b40;
            goto selected;
        case 0x6d:
            r->water10004 = 1;
            goto selected;
        case 0x3a: case 0xaa: case 0xab: case 0xc8: case 0xc9: case 0xca:
            *c->variation = 1;
            goto selected;
    }

ordinaryFlags:
    if (tool >= 0x8c && tool <= 0x95) *c->variation = 1;
    else switch (tool) {
        case 0x38: *c->variation = 1; break;
        case 0x3b: case 0xac: case 0xad: r->wall = 1; break;
        case 0x8a: r->road = 1; break;
        case 0x5c: case 0xb4: case 0x4d: case 0x4e: case 0x4f:
        case 0xbb: case 0xbc: case 0xbd:
            r->floodplainCount = 1;
            break;
        default:
            if (tool >= 0x41 && tool <= 0x45)
                *c->variation = (uint32_t)*c->orientation;
            else if (tool >= 0x29 && tool <= 0x2b) *c->variation = 0;
            break;
    }
selected:
    *input->currentWindow = WindowCity;
    ResetDrag(c);
}

/* Native 403E00 uses half-open signed rectangles and fresh popup counts. */
uint32_t CityBuildMenuHandleInput(
    const CityBuildMenuInputContext *c)
{
    const CityBuildSelectionContext *selection = c->selection;
    const int32_t original = Add(*c->expandedX, -258);
    int32_t x = original;
    int32_t previous = -1;
    uint32_t row = 0;

    if (*c->sidebarCollapsed == 1) x = Add(*c->collapsedX, -258);
    if (*selection->menu->editorActive == 1) x = original;
    const int32_t y = Add(*selection->popupYOffset, 110);
    x = Add(x, SignedBits(UINT32_C(161) -
        (uint32_t)UiLayoutLabelWidth(*c->labelWidth)));
    *c->focusedButton = GenericRectsGetFocus(x, y,
        c->rectangles, *selection->popupCount, *c->mouseX, *c->mouseY,
        c->focus);
    if (*selection->popupCount <= 0) return 0;
    do {
        const MenuRect *rectangle = &c->rectangles[row];
        previous = CityBuildMenuNextItem(selection->menu,
            *selection->menu->selectedCategory, previous);
        if (Add(x, rectangle->left) <= *c->mouseX &&
            *c->mouseX < Add(x, rectangle->right) &&
            Add(y, rectangle->top) <= *c->mouseY &&
            *c->mouseY < Add(y, rectangle->bottom) &&
            *c->leftPressed != 0) {
            const uint32_t item = (uint32_t)previous + 1u;
            *selection->buttonParameter = item;
            /* setType needs the construction owners; the item is still selected. */
            if (selection->requirements != NULL) CityBuildMenuSetType(selection);
            return item;
        }
        ++row;
    } while (SignedBits(row) < *selection->popupCount);
    return 0;
}

void CitySidebarCollapse(const CitySidebarActionContext *c)
{
    *c->slideStep = 0;
    *c->currentWindow = WindowCitySidebarSlide;
    CityViewSetViewportWithoutSidebar(c->view);
    CityViewCheckCameraBoundaries(c->view);
    (void)NativeReturnZero0047d350();
    SoundEffectRequestPlay(c->sound, c->soundDevice, 6);
}

void CityOverlayMenuOpen(const CitySidebarActionContext *c)
{
    *c->currentWindow = WindowCityOverlayMenu;
    *c->popupCount = 20;
    *c->popupYOffset = 40;
    *c->popupWidth = 12;
    *c->native7056e0 = 0;
    *c->overlaySubmenuOpen = 0;
    *c->overlaySubmenuCount = 0;
    *c->native7056d4 = 0;
    *c->overlaySubmenuIndex = 40;
    *c->native7056cc = 12;
    *c->redraw = 1;
}

void CityButtonMessageHelp(const CityMessageQueueContext *c,
    const uint32_t *secondaryParameter, uint8_t *redraw)
{
    CityMessageDialogShow(c, SignedBits(*secondaryParameter), 0);
    *redraw = 1;
}

void CityRefreshTombOverlay(const CityOverlayRefreshContext *c)
{
    for (int32_t building = 1; building <= *c->highestBuildingId;
        building = Add(building, 1)) {
        int32_t receiver;
        switch (c->buildings[building].buildingType) {
            case SmallRoyalTomb: receiver = 0; break;
            case MediumRoyalTomb: receiver = 1; break;
            case LargeRoyalTomb: receiver = 2; break;
            case GrandRoyalTomb: receiver = 3; break;
            default: continue;
        }
        RoyalTombUpdateMap(c->tombs[receiver], building);
    }
}

const int32_t overlayMenuRows[10]={0,31,45,1,3,5,6,7,4,51};
const int32_t overlayMenuSubmenus[6][30]={
    {0},{8,10,43,48,9},{11,12,13,14,15,16},{17,18,19},{21,23,22,24},{25,26,27,49,50}};
const int32_t overlayMenuRowSubmenu[11]={373,0,0,0,1,2,3,4,5,0,0};

/* Shared tail of 0x00409DA0/0x00409E00: back to the city, redraw and the
   tomb refresh 0x00547A60 they jump to. */
static void OverlayMenuClose(const OverlayMenuSelectContext *c)
{
    *c->currentWindow = WindowCity;
    *c->redraw = 1;
    if (c->refresh != NULL) CityRefreshTombOverlay(c->refresh);
}

/* Complete C translation of Pharaoh.exe 0x00409DA0. */
void OverlayMenuSelectRow(const OverlayMenuSelectContext *c)
{
    const int32_t overlay = overlayMenuRows[*c->buttonParameter];
    if (overlay == OverlayNone) {
        *c->previousOverlay = *c->overlay;
        *c->overlay = 0;
    } else if (overlay == OverlayReligion || overlay == OverlayWater || overlay == OverlayProblems || overlay == OverlayHideCliffs) {
        *c->previousOverlay = 0;
        *c->overlay = overlay;
    }
    OverlayMenuClose(c);
}

/* Complete C translation of Pharaoh.exe 0x00409E00. */
void OverlayMenuSelectSubmenuRow(const OverlayMenuSelectContext *c)
{
    const int32_t overlay =
        overlayMenuSubmenus[*c->submenu][*c->buttonParameter];
    if (overlay != OverlayNone) {
        *c->previousOverlay = 0;
        *c->overlay = overlay;
    }
    OverlayMenuClose(c);
}

void CityHotkeyToggleOverlay(const CityHotkeyContext *c,
    int32_t overlay)
{
    const uint8_t window = *c->currentWindow;
    if (window == WindowLegionCommand || window == WindowFortLegionCommand || window == WindowTransportCommand || window == WindowWarshipCommand)
        *c->currentWindow = WindowCity;
    else if (window == 18 || window == WindowTooltip) {
        if (*c->messageReturnWindow != WindowCity) return;
    } else if (window != WindowCity) return;

    if (*c->overlay == overlay) {
        *c->previousOverlay = overlay;
        *c->overlay = 0;
    } else {
        *c->previousOverlay = 0;
        *c->overlay = overlay;
    }
    *c->redraw = 1;
    CityRefreshTombOverlay(c->overlayRefresh);
}

PercentageScaleStatus CityHotkeyShowAdvisor(
    const CityHotkeyContext *c, uint32_t advisor)
{
    const uint8_t window = *c->currentWindow;
    if (window == WindowLegionCommand || window == WindowFortLegionCommand || window == WindowTransportCommand || window == WindowWarshipCommand)
        *c->currentWindow = WindowCity;
    else if (window == WindowAdvisors) {
        if (*c->advisors->activeAdvisor == advisor) {
            *c->currentWindow = WindowCity;
            *c->redraw = 1;
            AdvisorOpenClearListFilter(c->advisors,
                *c->advisors->initialize->currentPlayer);
            return PercentageScaleValue;
        }
    } else if (window != WindowCity) return PercentageScaleValue;
    *c->buttonParameter = advisor;
    return AdvisorsShowChecked(c->advisors);
}

void CityHotkeyGoToBookmark(const CityHotkeyContext *c,
    int32_t bookmark)
{
    const uint8_t window = *c->currentWindow;
    if (window == WindowLegionCommand || window == WindowFortLegionCommand) *c->currentWindow = WindowCity;
    else if (window != WindowCity) return;
    if (bookmark >= 0 && bookmark < 5 && c->bookmarks[bookmark * 2] >= 0) {
        CityViewFocusTile(c->view, c->bookmarks[bookmark * 2],
            c->focusX, c->focusY);
        *c->redraw = 1;
    }
}

static CityIngameResult InputResult(CityIngameDisposition kind)
{
    const CityIngameResult result = {kind, PercentageScaleValue};
    return result;
}

static CityIngameResult ArithmeticResult(PercentageScaleStatus status)
{
    const CityIngameResult result = {
        status == PercentageScaleValue ? CityInputHandled :
            CityInputArithmeticFault,
        status
    };
    return result;
}

CityIngameResult CityConstructionDrag(
    const CityConstructionDragContext *c)
{
    const ConstructionInputContext *input = c->input;
    if (*input->dragStarted == 0 || *c->selectedCell == 0)
        return InputResult(CityInputHandled);
    *input->byte605798 = 1;
    int32_t x, y;
    if (*c->placementLocked == 0) {
        y = *c->mapY;
        *c->fallbackCell = *c->selectedCell;
        x = *c->mapX;
        *input->startY = y;
        *input->startX = x;
    } else {
        x = *input->startX;
        y = *input->startY;
    }
    const int32_t tool = *input->tool;
    if (*c->editorActive != 0 && tool != 5 && tool != 88 && tool != 89 &&
        tool != 93) return InputResult(CityInputEditorPaintRequired);
    return ArithmeticResult(ConstructionPreview(c->preview,
        *input->endX, *input->endY, x, y, tool));
}

static void PrepareImageInput(const CityIngameDispatchContext *c)
{
    ImageButtonInputState *input = c->imageInput;
    input->cursorX = *c->frame->mouseX;
    input->cursorY = *c->frame->mouseY;
    input->leftPressed = *c->frame->leftPressed;
    input->rightPressed = *c->frame->rightReleased;
    input->leftDown = *c->frame->leftDown;
}

static int32_t ImageMouse(const CityIngameDispatchContext *c,
    const CityInputImageTable *table, int32_t x, int32_t y, int32_t count)
{
    PrepareImageInput(c);
    return ImageButtonsHandleMouse(x, y, table->records, count,
        *table->trailingTrigger, c->imageInput);
}

static void ImageTooltip(const CityIngameDispatchContext *c,
    const CityInputImageTable *table, int32_t x, int32_t y,
    int32_t count, int32_t first)
{
    ImageButtonsSetTooltip(x, y, table->records, count, first,
        *c->frame->mouseX, *c->frame->mouseY, c->tooltip);
}

static int32_t ProblemMouse(const CityIngameDispatchContext *c,
    int32_t x, int32_t y)
{
    c->genericInput->originX = x;
    c->genericInput->originY = y;
    /* The generic input owner also carries double-click/release/hold slots;
       they are the full live native state supplied by the host. */
    return GenericButtonsHandleMouse(c->genericInput,
        c->buttons->problem, 1);
}

static void SidebarHover(const CityIngameDispatchContext *c)
{
    const MinimapClickContext *click = c->minimap;
    const Minimap *minimap = click->minimap;
    /* hovered is shared by the hover writer and the minimap click reader. */
    BuildSidebarHoverUpdate(*c->frame->mouseX, *c->frame->mouseY,
        minimap->left, minimap->top, minimap->right, minimap->bottom,
        c->minimapHover);
}

static uint32_t MinimapMouse(const CityIngameDispatchContext *c)
{
    MinimapClickContext click = *c->minimap;
    click.mouseX = c->frame->mouseX;
    click.mouseY = c->frame->mouseY;
    click.hovered = c->minimapHover;
    /* Native 4061E0 reads LEFT PRESS, despite the older member name. */
    click.leftDown = c->frame->leftPressed;
    click.rightWentDown = c->frame->rightPressed;
    return MinimapSidebarClick(&click);
}

static void DispatcherPrefix(const CityIngameDispatchContext *c)
{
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
}

CityIngameResult CityIngameDispatch(
    const CityIngameDispatchContext *c)
{
    const uint8_t window = *c->currentWindow;
    if (window != WindowCity && window != WindowCityTopMenu && window != WindowCityBuildMenu && window != 18)
        return InputResult(CityInputOtherWindow);
    DispatcherPrefix(c);
    PrepareImageInput(c);

    if (window == WindowCityTopMenu) {
        const MenuBarFocusRecord *headers = *c->editorActive == 1 ?
            c->editorHeaders : c->gameHeaders;
        if (MenuDropdownHandleInput(c->dropdown, headers, 4) == 0 &&
            *c->frame->rightReleased != 0) MenuBarClose(c->menuBar);
        return InputResult(CityInputHandled);
    }
    if (window == 18) {
        if (*c->editorActive != 1 && *c->sidebarCollapsed == 0)
            (void)ProblemMouse(c, *c->expandedX, 24);
        return InputResult(CityInputHandled);
    }
    if (window == WindowCityBuildMenu) {
        if (*c->frame->rightReleased != 0) {
            *c->currentWindow = WindowCity;
            *c->redraw = 1;
            return InputResult(CityInputHandled);
        }
        if (c->buildMenu != NULL &&
            CityBuildMenuHandleInput(c->buildMenu) != 0)
            return InputResult(CityInputHandled);
        if (*c->editorActive == 1) {
            const uint8_t preview = (uint8_t)(*c->editorMapPreview != 0);
            if (ImageMouse(c, preview ? &c->buttons->editorPreview :
                &c->buttons->editorFull, *c->expandedX, 30, preview ? 3 : 15)) {
                *c->uiRedraw = 1;
                return InputResult(CityInputHandled);
            }
        }
        if (*c->sidebarCollapsed == 0) {
            if (ProblemMouse(c, *c->expandedX, 30))
                return InputResult(CityInputHandled);
            if (ImageMouse(c, &c->buttons->expandedBuild,
                *c->expandedX, 30, 16)) *c->uiRedraw = 1;
        } else if (*c->sidebarCollapsed == 1) {
            if (ImageMouse(c, &c->buttons->collapsedBuild,
                *c->collapsedX, 24, 12)) *c->uiRedraw = 1;
        }
        return InputResult(CityInputHandled);
    }

    *c->cityTransient = 0;
    const MenuBarFocusRecord *headers = *c->editorActive == 1 ?
        c->editorHeaders : c->gameHeaders;
    *c->menuFocus = MenuBarFocus(headers, 4,
        *c->frame->mouseX, *c->frame->mouseY);
    /* 0x00425F20 normally publishes the hovered header to 705730 while the
       menu chrome is drawn.  The Windows host draws that chrome separately,
       so retain the same live selection before 0x00426030 derives its active
       header pointer.  Without this, the first click indexes header -1. */
    if (*c->menuFocus != 0)
        *c->menuBar->selectedHeader = (uint32_t)*c->menuFocus;
    if (MenuBarSelect(c->menuBar, headers))
        return InputResult(CityInputHandled);
    if (*c->editorActive == 0 && c->tutorial != NULL)
        TutorialUpdateMissionMessages(c->tutorial);
    CameraScrollApply(c->scroll,
        CameraScrollDirection(c->scrollInput));
    if (*c->editorActive == 1)
        return InputResult(CityInputEditorDispatchRequired);

    if (*c->sidebarCollapsed == 0) {
        SidebarHover(c);
        if (MinimapMouse(c) != 0)
            return InputResult(CityInputHandled);
        if (CityRotateButtonInput(c->rotate) != 0)
            return InputResult(CityInputHandled);
        TopMenuHoverIndex(*c->frame->mouseX, *c->frame->mouseY,
            c->topInfoLeftEdges, c->topInfoFocus);
        if (*c->topInfoFocus != 0 && *c->frame->rightReleased != 0) {
            if (c->messages != NULL)
                CityTopMenuHelp(c->topInfoFocus, c->messages, c->redraw);
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->expandedExtra, *c->expandedX, 30, 2, 10);
        if (ImageMouse(c, &c->buttons->expandedExtra, *c->expandedX, 30, 2)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->expandedBuild, *c->expandedX, 30, 16, 30);
        if (ProblemMouse(c, *c->expandedX, 30))
            return InputResult(CityInputHandled);
        if (ImageMouse(c, &c->buttons->expandedBuild, *c->expandedX, 30, 16)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->expandedTop, *c->expandedX, 30, 2, 50);
        if (ImageMouse(c, &c->buttons->expandedTop, *c->expandedX, 30, 2)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
    } else if (*c->sidebarCollapsed == 1) {
        if (CityRotateButtonInput(c->rotate) != 0)
            return InputResult(CityInputHandled);
        TopMenuHoverIndex(*c->frame->mouseX, *c->frame->mouseY,
            c->topInfoLeftEdges, c->topInfoFocus);
        if (*c->topInfoFocus != 0 && *c->frame->rightReleased != 0) {
            if (c->messages != NULL)
                CityTopMenuHelp(c->topInfoFocus, c->messages, c->redraw);
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->collapsedExpand, *c->collapsedX, 24, 1, 10);
        if (ImageMouse(c, &c->buttons->collapsedExpand, *c->collapsedX, 24, 1)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->collapsedBuild, *c->collapsedX, 24, 12, 30);
        if (ImageMouse(c, &c->buttons->collapsedBuild, *c->collapsedX, 24, 12)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
    }

    CityViewMouseSelect(c->map);
    *c->constructionPlaceOk = 0;
    /* Map input needs selection, construction, drag and finish owners. Until
       they are bound the map path is skipped and the legacy path handles it. */
    if (c->selection == NULL || c->construction == NULL ||
        c->drag == NULL || c->finish == NULL)
        return InputResult(CityInputUnboundSkipped);
    if (*c->selection->selectedGrid == 0)
        return InputResult(CityInputHandled);
    if (*c->frame->leftPressed != 0) {
        if (CitySelectLegion(c->selection) != 0 ||
            CitySelectTransportLive(c->selection) != 0 ||
            CitySelectWarshipLive(c->selection) != 0)
            return InputResult(CityInputHandled);
        ConstructionBegin(c->construction);
        return InputResult(CityInputHandled);
    }
    if (*c->frame->leftDown != 0) return CityConstructionDrag(c->drag);
    if (*c->frame->leftReleased != 0)
        return ArithmeticResult(ConstructionFinish(c->finish));
    if (*c->frame->rightReleased == 0)
        return InputResult(CityInputHandled);
    if (ConstructionCancelLive(c->construction) != 0)
        return InputResult(CityInputHandled);
    return InputResult(CityInputOpenBuildingInfo);
}
