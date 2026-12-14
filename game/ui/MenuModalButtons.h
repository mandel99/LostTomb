#pragma once

#include <stdint.h>

typedef struct MenuModalPlayer {
    int32_t limit;
    int32_t current;
    uint32_t gate;
    uint32_t priceMode;
    int32_t priceModeOne;
    int32_t priceModeTwo;
} MenuModalPlayer;

typedef struct MenuModalState {
    uint8_t currentScreen;
    uint8_t redrawRequested;
    uint32_t buttonParameter;
    uint32_t cursorX;
    uint32_t cursorY;
    uint32_t savedCursorX;
    uint32_t savedCursorY;
    MenuModalPlayer *player;
    void (*resetModalState)(void *userData);
    void *userData;
} MenuModalState;

void MenuModalOpenEventList(MenuModalState *state);
void MenuModalOpenGods(MenuModalState *state);
void MenuModalOpenDonate(MenuModalState *state);
void MenuModalOpenSalary(MenuModalState *state);
void MenuModalOpenGift(MenuModalState *state);
void MenuModalCloseTrade(MenuModalState *state);
