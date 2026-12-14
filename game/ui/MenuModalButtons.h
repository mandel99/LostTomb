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

void MenuModalOpen27(MenuModalState *state);
void MenuModalOpen46(MenuModalState *state);
void MenuModalOpen2d(MenuModalState *state);
void MenuModalOpen2cOr4d(MenuModalState *state);
void MenuModalOpen2e(MenuModalState *state);
void MenuModalCloseTrade(MenuModalState *state);
