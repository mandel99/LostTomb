#pragma once

#include <stdint.h>

#include "ui/GenericButtonInput.h"
#include "ui/MenuButtonLayoutInit.h"

typedef struct MenuLayoutSlot {
    MenuLayoutNode *node;
    int32_t initialized;
} MenuLayoutSlot;

typedef struct LayoutHighlightState {
    int32_t editMode; /* 0x00E94D98 */
    int32_t mouseX, mouseY; /* 0x00E38E34/E38E30 */
    int32_t markedX, markedY; /* 0x00E94600/04 */
    int32_t markedKeyX, markedKeyY; /* 0x00E945F8/FC */
    int32_t markedWidth, markedHeight; /* 0x00E94608/0C */
    void *userData;
    void (*clearHighlight)(void *userData); /* 0x004D6050 */
    void (*drawBorder)(void *userData, int32_t style, int32_t x, /* 0x00536C30 */
        int32_t y, int32_t width, int32_t height, uint32_t color);
} LayoutHighlightState;

void UiLayoutHighlight(LayoutHighlightState *state,
    int32_t kind, int32_t x, int32_t y, int32_t width, int32_t height,
    int32_t baseX, int32_t baseY, int32_t offsetX, int32_t offsetY);

typedef struct ButtonLayoutState {
    int32_t windowKey; /* 0x00E38DDA, byte window id */
    int32_t windowSevenLayoutBase; /* 0x00605A44 */
    int32_t highlightMode; /* 0x00E94D98 */
    MenuLayoutSlot *slotsByKey;

    const GenericButton *selectedButton; /* 0x00E94DA0 */
    int32_t selectedButtonIndex; /* 0x00E94DA4 */
    int32_t selectedLeft; /* 0x00E94600 */
    int32_t selectedTop; /* 0x00E94604 */
    int32_t selectedWidth; /* 0x00E94608 */
    int32_t selectedHeight; /* 0x00E9460C */
    int32_t highlightedButtonIndex; /* 0x00E945F8 */
    int32_t highlightAuxiliaryState; /* 0x00E945FC */

    /* Optional borrowed E94618 table: lists[1] and buttonsInitialized are
       used in place. NULL preserves the normalized slotsByKey path. */
    UiLayoutEntry *actualEntriesByKey; /* 0x00E94618 */
} ButtonLayoutState;

typedef struct ButtonLayoutOperations {
    void *context;
    void (*setClipRectangle)(void *context, /* 0x00536820 */
        int32_t left, int32_t top, int32_t width, int32_t height);
    void (*drawHighlightRectangle)(void *context, int32_t style, /* 0x00536C30 */
        int32_t x, int32_t y, int32_t width, int32_t height,
        uint32_t color);
} ButtonLayoutOperations;

/* Original entry 0x004D6740. buttonCount is intentionally unused by the
   native function; buttonIndex is a one-based hit result from the caller. */
int32_t UiLayoutButtons(ButtonLayoutState *state,
    const ButtonLayoutOperations *operations,
    int32_t originX, int32_t originY,
    GenericButton *buttons, int32_t buttonCount,
    int32_t buttonIndex);
