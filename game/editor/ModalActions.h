#pragma once

#include <stdint.h>

#include "editor/PopupActions.h"

typedef struct EditorModalState {
    uint32_t windowX; /* 0x00E38DA8 */
    uint32_t windowY; /* 0x00E38DA4 */
    int32_t firstNumber; /* 0x007848F8 */
    int32_t secondNumber; /* 0x00784C94 */
    int32_t thirdNumber; /* 0x00784DDC */
    int16_t wordChoice; /* 0x007848FC */
    uint8_t palette; /* 0x00784CB0 */
    uint8_t floodRevalidation; /* 0x00BCA30C */
    uint8_t optionEnabled; /* 0x00784CBD */
    uint8_t redrawRequested; /* 0x00E38DCA */
    void (*openNumber)(void *userData, int32_t x, int32_t y,
        int32_t width, uint8_t *target8, int16_t *target16, int32_t *target32,
        int32_t mode); /* 0x00403790 */
    void (*openSelection)(void *userData,
        SelectionPopupRequest request); /* 0x00403C00 */
    void (*revalidateWater)(void *userData); /* 0x00486E70 */
    void (*refreshTiles)(void *userData); /* 0x004DEA50 */
    void *userData;
} EditorModalState;

void EditorOpenFirstNumber(EditorModalState *state);
void EditorOpenSecondNumber(EditorModalState *state);
void EditorOpenThirdNumber(EditorModalState *state);
void EditorOpenWordSelection(EditorModalState *state);
void EditorCyclePalette(EditorModalState *state);
void EditorToggleOption(EditorModalState *state);
uint32_t EditorApplyPalette(EditorModalState *state,
    uint8_t palette);
