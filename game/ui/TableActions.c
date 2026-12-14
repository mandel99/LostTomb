#include "ui/TableActions.h"

void MenuTableReset(MenuTableState *state)
{
    MenuTablePlayer *player = state->player;
    player->value0 = 0;
    player->value1 = 0;
    player->value2 = 0;
    state->refreshTable(state->userData);
    state->globalValue = 0;
    state->redrawRequested = 1;
}

void MenuTableSecondary(MenuTableState *state)
{
    state->runSecondaryAction(state->userData);
}

void MenuTableDecrement(MenuTableState *state)
{
    MenuTablePlayer *player = state->player;
    uint32_t value = player->adjustable - 1u;
    state->selectedValue = value;
    if ((int32_t)value > 1) {
        value = 1;
        state->selectedValue = value;
    }
    player->adjustable = value;
    state->currentScreen = 1;
    state->redrawRequested = 1;
}
