#include "ui/MenuModalButtons.h"

void MenuModalOpen27(MenuModalState *state)
{
    state->currentScreen = 0x27;
    state->redrawRequested = 1;
}

void MenuModalOpen46(MenuModalState *state)
{
    state->currentScreen = 0x46;
    state->redrawRequested = 1;
}

void MenuModalOpen2d(MenuModalState *state)
{
    state->currentScreen = 0x2d;
    if (state->player->current > state->player->limit)
        state->player->current = state->player->limit;
    state->redrawRequested = 1;
}

void MenuModalOpen2cOr4d(MenuModalState *state)
{
    if (state->player->gate == 0u) return;
    if (state->buttonParameter == 0u) {
        state->currentScreen = 0x2c;
        state->redrawRequested = 1;
        return;
    }
    state->savedCursorX = state->cursorX;
    state->savedCursorY = state->cursorY;
    state->resetModalState(state->userData);
    state->currentScreen = 0x4d;
    state->redrawRequested = 1;
}

void MenuModalOpen2e(MenuModalState *state)
{
    state->currentScreen = 0x2e;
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
    if (state->currentScreen == 0x2c) {
        state->currentScreen = 7;
        state->redrawRequested = 1;
        return;
    }
    if (state->currentScreen == 0x4d) state->currentScreen = 9;
    state->redrawRequested = 1;
}
