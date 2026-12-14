#include "editor/NavigationButtons.h"

static void OpenScreen(EditorNavigationState *state, uint8_t screen)
{
    *state->currentScreen = screen;
    *state->redrawRequested = 1;
}

void EditorOpenFlood(EditorNavigationState *state)
{
    OpenScreen(state, 0x19);
}

void EditorOpenAllowedBuildings(
    EditorNavigationState *state)
{
    OpenScreen(state, 0x1b);
}

void EditorOpenWinCriteria(EditorNavigationState *state)
{
    OpenScreen(state, 0x1c);
}

void EditorOpenSettings(EditorNavigationState *state)
{
    OpenScreen(state, 0x25);
}

void EditorSettingsMilestone(EditorNavigationState *state)
{
    EditorNumericShow(state->numericDialog, 300, 100,
        EditorNumericInt32, 0, 0,
        &state->milestones[state->buttonParameter],
        EditorNumericPlain);
    *state->redrawRequested = 1;
}

void EditorSettingsStartYear(
    EditorNavigationState *state)
{
    OpenScreen(state, 0x16);
}

/* Initial flood season: 150..255 days in steps of 15, wrapping to 150. */
void EditorFloodCycleSeason(EditorNavigationState *state)
{
    int32_t step = state->flood->initialSeason / 15 - 9;
    if (step < 0 || step > 7) step = 0;
    state->flood->initialSeason = (step * 3 + 30) * 5;
}

/* Initial flood duration: 60, 90 or 120 days. */
void EditorFloodCycleDuration(EditorNavigationState *state)
{
    int32_t step = state->flood->initialDuration / 30 + 1;
    if (step > 4) step = 2;
    state->flood->initialDuration = step * 30;
}

/* Initial flood quality: 0..100 in steps of 20. */
void EditorFloodCycleQuality(EditorNavigationState *state)
{
    int32_t quality = state->flood->initialQuality + 20;
    if (quality > 100) quality = 0;
    state->flood->initialQuality = quality;
}

void EditorStartYearOpenInput(EditorNavigationState *state)
{
    EditorNumericShow(state->numericDialog, 240, 180,
        EditorNumericInt16, 0, state->startYear, 0,
        EditorNumericPlain);
    *state->redrawRequested = 1;
}

/* Negative years are BC. */
void EditorStartYearToggleEra(EditorNavigationState *state)
{
    *state->redrawRequested = 1;
    *state->startYear = (int16_t)(0u - (uint32_t)(uint16_t)*state->startYear);
}

/* Button parameter 1 steps back, 0 forward, through briefing images 0..26. */
void EditorBriefImageCycle(EditorNavigationState *state)
{
    if (state->buttonParameter == 1) --*state->briefImage;
    else if (state->buttonParameter == 0) ++*state->briefImage;
    if (*state->briefImage < 0) *state->briefImage = 26;
    else if (*state->briefImage > 26) *state->briefImage = 0;
    *state->redrawRequested = 1;
}

/* Complete C translation of native 0x0040CE70: a resource no city trades
   shows popup 0x2E; otherwise the numeric dialog edits its buy or sell
   price. */
void EditorTradePriceEdit(const EditorTradePriceButtons *b)
{
    const int32_t resource = b->resources[*b->row];
    if (b->sells(b->userData, resource) == 0 &&
        b->buys(b->userData, resource) == 0) {
        b->openPopup(b->userData, 0x2e, b->noOperation, 1);
        *b->redrawRequested = 1;
        return;
    }
    b->numericShow(b->userData, *b->originX + 0x2d, *b->originY + 0x2d,
        4, NULL, NULL, &b->prices[*b->buttonParameter + resource * 2], 0);
    *b->redrawRequested = 1;
}

/* Complete C translation of native 0x0040CEF0: every listed resource gets
   its default buy and sell price. */
void EditorTradePricesReset(const EditorTradePriceButtons *b)
{
    for (int32_t i = 0; i < 36; ++i) {
        const int32_t resource = b->resources[i];
        b->prices[resource * 2] = b->defaultPrices[resource * 2];
        b->prices[resource * 2 + 1] = b->defaultPrices[resource * 2 + 1];
    }
}
