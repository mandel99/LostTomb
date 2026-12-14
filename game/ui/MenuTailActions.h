#pragma once

#include <stdint.h>

typedef struct MenuTailPlayer {
    uint32_t hidden;
    uint16_t flagOption;
} MenuTailPlayer;

typedef struct MenuTailState {
    uint32_t buttonParameter;
    uint8_t modalFinished;
    uint32_t modalResult;
    uint32_t rowCount;
    uint32_t originX;
    uint32_t originY;
    const uint32_t *slotValues;
    const uint8_t *slotEnabled;
    const void *const *slotButtons;
    uint8_t buttonScanActive;
    uint8_t buttonScanComplete;
    MenuTailPlayer *players;
    uint32_t currentPlayer;
    uint32_t focusedButton;
    void (*drawButton)(void *userData, int32_t x, int32_t y,
        const void *button, int32_t count, int32_t id);
    int32_t (*handleButton)(void *userData, int32_t x, int32_t y,
        const void *button, int32_t count);
    void (*drawLayoutWidget)(void *userData, int32_t style, int32_t x,
        int32_t y, int32_t width, int32_t height, int32_t flags,
        int32_t originX, int32_t originY);
    void *userData;
} MenuTailState;

void MenuModalChoose(MenuTailState *state);
void MenuTailButtons(MenuTailState *state);
void MenuTailPlayerWidget(MenuTailState *state);
