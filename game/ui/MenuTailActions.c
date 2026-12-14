#include "ui/MenuTailActions.h"

void MenuModalChoose(MenuTailState *state)
{
    state->modalFinished = 1;
    state->modalResult = state->buttonParameter;
}

void MenuTailButtons(MenuTailState *state)
{
    const uint32_t row = state->rowCount * 16u - 40u;
    uint32_t advance = 0;
    uint32_t slot;
    state->buttonScanActive = 1;
    for (slot = 0; slot < 15u; ++slot) {
        const void *buttons;
        uint32_t x;
        uint32_t y;
        if (state->slotValues[slot] == 0u || state->slotEnabled[slot] == 0u)
            continue;
        buttons = state->slotButtons[slot];
        y = state->originY;
        x = state->originX;
        state->drawButton(state->userData,
            (int32_t)(x + advance + 40u), (int32_t)(y + row),
            buttons, 1, (int32_t)(slot + 40u));
        buttons = state->slotButtons[slot];
        y = state->originY;
        x = state->originX;
        if (state->handleButton(state->userData,
                (int32_t)(x + advance + 40u), (int32_t)(y + row),
                buttons, 1) != 0) {
            return;
        }
        advance += 27u;
    }
    state->buttonScanComplete = 0;
}

void MenuTailPlayerWidget(MenuTailState *state)
{
    const MenuTailPlayer *player =
        &state->players[state->currentPlayer];
    int32_t flags = 0;
    if (player->hidden != 0u) return;
    if (player->flagOption != 0u) flags = state->focusedButton == 1u;
    state->drawLayoutWidget(state->userData, 0,
        (int32_t)(state->originX + 82u),
        (int32_t)(state->originY + 153u), 300, 20, flags,
        (int32_t)state->originX, (int32_t)state->originY);
}
