#include "ui/MenuModalButtons.h"
#include "ui/WindowIds.h"

void MenuModalOpen27(MenuModalState *state)
{
    state->currentScreen = WindowEditorEventList;
    state->redrawRequested = 1;
}

void MenuModalOpen46(MenuModalState *state)
{
    state->currentScreen = WindowEditorGods;
    state->redrawRequested = 1;
}

void MenuModalOpen2d(MenuModalState *state)
{
    state->currentScreen = WindowDonate;
    if (state->player->current > state->player->limit)
        state->player->current = state->player->limit;
    state->redrawRequested = 1;
}

void MenuModalOpen2cOr4d(MenuModalState *state)
{
    if (state->player->gate == 0u) return;
    if (state->buttonParameter == 0u) {
        state->currentScreen = WindowSalary;
        state->redrawRequested = 1;
        return;
    }
    state->savedCursorX = state->cursorX;
    state->savedCursorY = state->cursorY;
    state->resetModalState(state->userData);
    state->currentScreen = WindowSalaryFromInfo;
    state->redrawRequested = 1;
}

void MenuModalOpen2e(MenuModalState *state)
{
    state->currentScreen = WindowGift;
    if (state->player->priceMode == 2u &&
        state->player->priceModeTwo > state->player->limit) {
        state->player->priceMode = 1;
    }
    if (state->player->priceMode == 1u &&
        state->player->priceModeOne > state->player->limit) {
        state->player->priceMode = 0;
    }
    state->redrawRequested = 1;
}

void MenuModalCloseTrade(MenuModalState *state)
{
    if (state->currentScreen == WindowSalary) {
        state->currentScreen = WindowAdvisors;
        state->redrawRequested = 1;
        return;
    }
    if (state->currentScreen == WindowSalaryFromInfo) state->currentScreen = WindowBuildingInfo;
    state->redrawRequested = 1;
}
