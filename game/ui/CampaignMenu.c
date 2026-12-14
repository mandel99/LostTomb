#include "ui/CampaignMenu.h"
#include "ui/MenuModeIds.h"

enum { CampaignMenuWindow = 0x17 };

int32_t CampaignMenuPeriodValid(int32_t period)
{
    return period >= 0 && period < 9;
}

uint32_t CampaignMenuPeriodLockMask(uint32_t period)
{
    return period & UINT32_C(0xffffff00);
}

int32_t CampaignMenuImageButtonCount(
    uint32_t campaignMode, uint32_t selectedPeriod,
    uint32_t latestPeriod)
{
    if (campaignMode == CampaignMenuFamily) return selectedPeriod == latestPeriod;
    return ((int8_t)CampaignMenuPeriodLockMask(selectedPeriod)
        != 0) ? 0 : 2;
}

/* Typed logical callback 0x0041BB10; native entry is stored in the button table. */
void CampaignMenuSelectPeriod(
    CampaignMenuState *state, uint32_t period)
{
    *state->redrawRequested = 1;
    *state->selectedPeriod = period;
}

/* Typed logical callback 0x0041C310; native entry is stored in the button table. */
int32_t CampaignMenuOpenIndividualMissions(
    CampaignMenuState *state,
    const CampaignMenuOperations *operations)
{
    if (*state->currentWindowId != CampaignMenuWindow ||
        *state->campaignMode != CampaignMenuExploreHistory) return 0;
    *state->mapList = MapSelectionListCampaignMissions;
    *state->returnsToFrontMenu = 0;
    *state->selectionFlag = 0;
    *state->mapMode = MapSelectionInfoPriorResults;
    operations->showIndividualMissions(operations->userData);
    *state->redrawRequested = 1;
    return 1;
}

/* Typed logical callback 0x0041C350; native entry is stored in the button table. */
int32_t CampaignMenuOpenCampaigns(
    CampaignMenuState *state)
{
    if (*state->currentWindowId == CampaignMenuWindow) return 0;
    *state->currentWindowId = CampaignMenuWindow;
    *state->campaignMode = CampaignMenuExploreHistory;
    *state->redrawRequested = 1;
    return 1;
}

const char *const campaignPeriodMovies[5][2] = {
    {"Binks\\low\\pre_dynastic_small.bik",
     "Binks\\high\\pre_dynastic_big.bik"},
    {"Binks\\low\\archaic_small.bik",
     "Binks\\high\\archaic_big.bik"},
    {"Binks\\low\\old_kingdom_small.bik",
     "Binks\\high\\old_kingdom_big.bik"},
    {"Binks\\low\\middle_kingdom_small.bik",
     "Binks\\high\\middle_kingdom_big.bik"},
    {"Binks\\low\\new_king_small.bik",
     "Binks\\high\\new_king_big.bik"}
};

/* Typed logical callback 0x0041BB70; native entry is stored in the button table. */
void CampaignMenuStartSelected(
    CampaignMenuState *state,
    const CampaignMenuOperations *operations)
{
    const uint32_t period = *state->selectedPeriod;
    const uint32_t mode = *state->campaignMode;

    if (mode == CampaignMenuFamily && period != *state->latestPeriod) return;

    *state->missionId = 0;
    *state->returnsToFrontMenu = 0;
    *state->selectionFlag = 0;
    *state->scenarioMode = 0;
    *state->campaignStarted = 1;
    *state->redrawRequested = 1;
    *state->selectionKind = (mode != 0) + 1;

    if (period < 5) {
        /* The low or high resolution movie, centred as a 480x286 frame. */
        (void)operations->playVideo(*state->videoPlayer,
            state->periodMovies[period][*state->videoMemory >= 0xe9],
            (*state->screenWidth - 480) / 2,
            (*state->screenHeight - 286) / 2);
    }
    operations->startCampaign(operations->userData, *state->selectedPeriod);
    if ((uint8_t)*state->missionId == UINT8_C(0x7f)) {
        *state->currentWindowId = UINT8_C(0x34);
    } else {
        operations->beginBriefing(operations->userData);
    }
}

/* Complete C translation of Pharaoh.exe 0x00418140. */
int32_t CampaignBriefingMessageId(
    const CampaignIndex *index, const SettingsFile *settings,
    uint32_t isCustomScenario)
{
    const int32_t link = settings->campaignLink;
    int32_t message;

    if (isCustomScenario == 0 && link >= 0 && link < index->count) {
        message = index->records[link].link.introId;
        if (settings->classicalNames == 0) return message;
        if (message > 438) return message + 15;
    } else {
        if (settings->missionId == 0x7f) return 200;
        message = settings->missionId;
    }
    return message + 200;
}

/* Complete C translation of Pharaoh.exe 0x004181E0. */
void CampaignBeginBriefing(
    const CampaignBriefingContext *context)
{
    TimedWindowTransitionStart(&context->transition,
        0, UINT8_C(0x35), 1000);
    context->briefing->started = 0;
    context->briefing->scrollPosition = 0;
    context->briefing->scrollDrag = 0;
    context->briefing->messageId = CampaignBriefingMessageId(
        context->index, context->settings, context->isCustomScenario);
}

void CampaignMenuDrawBackground(ImageDrawContext *drawing,
    int32_t image, int32_t originX, int32_t originY,
    int32_t *loadingProgress, uint8_t *menuRedraw)
{
    (void)ImageDraw(drawing, image, originX - 0xc0, originY - 0x90);
    *loadingProgress = 100;
    *menuRedraw = 1;
}

void CampaignMenuDraw(const CampaignMenuDrawContext *context)
{
    const CampaignMenuState *const menu = context->menuState;
    const uint32_t mode = *menu->campaignMode;
    const uint32_t selectedPeriod = *menu->selectedPeriod;
    const uint32_t latestPeriod = *menu->latestPeriod;
    const int32_t originX = *context->screenOriginX00e38da8;
    const int32_t originY = *context->screenOriginY00e38da4;
    const BitmapTextCenteredNativeContext titleDraw = {
        context->font00f56fb4, context->textDrawState,
        context->glyphMap, context->centerOffset00e20770
    };
    const BitmapTextCenteredNativeContext periodTitleDraw = {
        context->font00f56fbc, context->textDrawState,
        context->glyphMap, context->centerOffset00e20770
    };
    const BitmapTextCatalogCenteredNativeContext catalogCentered = {
        context->textSelection, &periodTitleDraw,
        context->currentText00e20768, context->resetFlag00d3b504
    };
    const BitmapWrappedNativeContext wrappedPeriodDraw = {
        context->font00f56f94, context->textDrawState,
        context->wrappedWordMetrics, context->lineBuffer00e3439c,
        context->maximumWidth00e2076c
    };
    const BitmapWrappedNativeContext wrappedFooterDraw = {
        context->font00f56f8c, context->textDrawState,
        context->wrappedWordMetrics, context->lineBuffer00e3439c,
        context->maximumWidth00e2076c
    };
    const BitmapTextCatalogWrappedNativeContext wrappedPeriod = {
        context->textSelection, &wrappedPeriodDraw,
        context->currentText00e20768
    };
    const BitmapTextCatalogWrappedNativeContext wrappedFooter = {
        context->textSelection, &wrappedFooterDraw,
        context->currentText00e20768
    };
    int32_t titleImage;
    int32_t titleY;
    int32_t selectedUnavailable = 0;
    char expandedTitle[212];

    *context->layoutX00d3b56c =
        (0x400 - *context->screenWidth00e38db0) / 2;
    *context->layoutWidth00d3b574 = *context->screenWidth00e38db0;
    *context->layoutY00d3b568 =
        (0x300 - *context->screenHeight00e38dac) / 2;
    *context->layoutHeight00d3b570 = *context->screenHeight00e38dac;
    *context->menuRedrawFlag00e38dc9 = 1;

    titleY = originY + (mode == CampaignMenuFamily ? 0x3c : 0x38);
    if (selectedPeriod < 5) {
        titleImage = *context->titleImageBase00f55c94 +
            (int32_t)selectedPeriod;
    } else if (selectedPeriod == 5) {
        titleImage = *context->periodImageBase00f57314 + 4;
    } else if (selectedPeriod == 6) {
        titleImage = *context->periodImageBase00f57314 + 2;
    } else if (selectedPeriod == 7) {
        titleImage = *context->periodImageBase00f57314 + 5;
    } else {
        titleImage = *context->periodImageBase00f57314 + 7;
    }
    (void)ImageDraw(context->imageDraw, titleImage,
        originX + 0x4e, titleY);

    TextSelect(context->textSelection, 0x125,
        mode == CampaignMenuFamily ? 5 : 6);
    *context->currentText00e20768 = context->textSelection->current;
    const uint32_t savedTextFormat = *context->textFormatMode00784f0c;
    *context->textFormatMode00784f0c = 0;
    EventTextExpand(context->tokenEntries,
        context->tokenOperations, *context->currentText00e20768,
        expandedTitle, 200);
    *context->textFormatMode00784f0c = savedTextFormat;
    BitmapTextDrawCenteredNative(&titleDraw,
        (const uint8_t *)expandedTitle, originX + 0x14,
        originY + 0x11, 600, *context->fontId00f56fb4, 0);

    if (CampaignMenuPeriodValid((int32_t)selectedPeriod)) {
        BitmapTextDrawCatalogCenteredNative(&catalogCentered,
            0x126, (int32_t)(selectedPeriod * 4u), originX + 0x153,
            originY + 0x3c, 0x11b, *context->fontId00f56fbc, 0);

        int32_t descriptionEntry;
        if (mode == CampaignMenuFamily) {
            descriptionEntry = selectedPeriod < latestPeriod ? 1 :
                (selectedPeriod != latestPeriod) + 2;
        } else {
            descriptionEntry =
                ((uint8_t)CampaignMenuPeriodLockMask(
                    selectedPeriod) != 0) + 2;
        }
        BitmapTextDrawCatalogWrappedNative(&wrappedPeriod,
            0x126, descriptionEntry + (int32_t)(selectedPeriod * 4u),
            originX + 0x15b, originY + 0x74, 0x10d,
            *context->fontId00f56f94, 0);
    }

    for (int32_t row = 0; row < 9; ++row) {
        const CampaignMenuRenderRecord *const record =
            &context->geometry0057be78[row];
        const int32_t rowWidth =
            (int32_t)record->rect.right - record->rect.left;
        const int32_t rowX = record->rect.left + originX;
        const int32_t rowY = record->rect.top + originY;
        const int32_t focused = *context->selectedRow007056c8 == row + 1;
        int32_t available;

        if (mode == CampaignMenuFamily) {
            available = (uint32_t)row != latestPeriod;
        } else {
            const int32_t rowPeriod = record->periodId;
            available = CampaignMenuPeriodValid(rowPeriod) &&
                (uint8_t)CampaignMenuPeriodLockMask(
                    (uint32_t)rowPeriod) != 0;
        }
        if ((uint32_t)row == selectedPeriod) {
            selectedUnavailable = !available;
        }

        const int32_t fontId = available ?
            *context->fontId00f56fa4 : *context->fontId00f56f8c;
        const int32_t widthBlocks =
            (rowWidth + ((rowWidth >> 31) & 0x0f)) >> 4;
        LargeLabelDrawAnimated(context->labelRenderer, 6,
            rowX, rowY, widthBlocks, !available && focused);
        MenuDrawCenteredRect(context->menuRenderer, 0x1b,
            row, &record->rect, fontId, 0, 0, 6);
    }

    if (mode == CampaignMenuFamily || mode == CampaignMenuExploreHistory) {
        BitmapTextDrawCatalogWrappedNative(&wrappedFooter,
            0x126, 0x29, originX + 0x1e, originY + 0x10a,
            0x90, *context->fontId00f56f8c, 0);
        BitmapTextDrawCatalogWrappedNative(&wrappedFooter,
            0x126, 0x2a, originX + 0x1e, originY + 0x16e,
            0x90, *context->fontId00f56f8c, 0);
    }

    if (mode == CampaignMenuExploreHistory) {
        for (int32_t button = 0; button < 2; ++button) {
            const MenuRect *const rect =
                &context->geometry0057be78[button + 9].rect;
            const int32_t selected = button == 1 ||
                *context->selectedRow007056c8 == button + 10;
            MenuDrawBorderRect(context->menuRenderer, 0,
                rect, selected, 0, 0);
            MenuDrawCenteredRect(context->menuRenderer, 0x126,
                button == 0 ? 0x26 : 0x27, rect,
                *context->fontId00f56f8c, 0, 4, 7);
        }
    }

    if (selectedUnavailable) {
        if (mode == CampaignMenuFamily) {
            BitmapTextDrawSelectionNative(
                context->font00f56f8c, context->textDrawState,
                context->textSelection, 0x126, 0x24,
                originX + 0x1a4, originY + 0x1bd,
                *context->fontId00f56f8c, 0);
            *context->windowRedrawRequest = 1;
            return;
        }
        BitmapTextDrawSelectionNative(
            context->font00f56f8c, context->textDrawState,
            context->textSelection, 0x126, 0x25,
            originX + 0x226, originY + 0x1bd,
            *context->fontId00f56f8c, 0);
        BitmapTextDrawSelectionNative(
            context->font00f56f8c, context->textDrawState,
            context->textSelection, 0x2c, 0xd9,
            originX + 0x17c, originY + 0x1bd,
            *context->fontId00f56f8c, 0);
    }

    *context->windowRedrawRequest = 1;
}
