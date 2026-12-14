#pragma once

#include <stdint.h>

typedef struct MenuTablePlayer {
    uint32_t value0;
    uint32_t value1;
    uint32_t value2;
    uint32_t adjustable;
} MenuTablePlayer;

/* player is the current player's cells at 0x00EA600C in its 0x49D8-byte
   player record (0x00EA1870 + 0x49D8 * current player 0x00EAAC28). */
typedef struct MenuTableState {
    MenuTablePlayer *player;
    uint32_t selectedValue; /* 0x00E39080 */
    uint32_t globalValue;
    uint8_t currentScreen; /* 0x00E38DDA */
    uint8_t redrawRequested; /* 0x00E38DCA */
    void (*refreshTable)(void *userData);
    void (*runSecondaryAction)(void *userData);
    void *userData;
} MenuTableState;

void MenuTableReset(MenuTableState *state);
void MenuTableSecondary(MenuTableState *state);
void MenuTableDecrement(MenuTableState *state);
