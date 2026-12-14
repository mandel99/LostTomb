#pragma once

#include <stdint.h>

#include "runtime/SoundEffectRequest.h"

typedef struct MousePoint {
    int32_t x;
    int32_t y;
} MousePoint;

typedef struct MouseUpdateState {
    uint32_t cursorSampleEnabled; /* 0x00E38DCC */
    int32_t cursorScreenX; /* 0x00E38DC4 */
    int32_t cursorScreenY; /* 0x00E38DC0 */
    int16_t cursorSampleX; /* 0x00E38E0A */
    int16_t cursorSampleY; /* 0x00E38E08 */

    int32_t dragState; /* 0x00E38E14 */
    int32_t dragAnchorX; /* 0x00E38E1C */
    int32_t dragAnchorY; /* 0x00E38E18 */
    int32_t logicalX; /* 0x00E38E34 */
    int32_t logicalY; /* 0x00E38E30 */
    int32_t previousLogicalX; /* 0x00E38E10 */
    int32_t previousLogicalY; /* 0x00E38E0C */

    uint8_t rawButtonBits; /* 0x00E38E07 */
    uint8_t leftButtonDown; /* 0x00E38E00 */
    uint8_t rightButtonDown; /* 0x00E38DF4 */
    uint8_t previousLeftButtonDown; /* 0x00E38DF9 */
    uint8_t previousRightButtonDown; /* 0x00E38DED */
    uint8_t leftButtonPressed; /* 0x00E38E03 */
    uint8_t leftButtonReleased; /* 0x00E38E04 */
    uint8_t rightButtonPressed; /* 0x00E38DF7 */
    uint8_t rightButtonReleased; /* 0x00E38DF8 */
    uint8_t rightButtonAuxiliary; /* 0x00E38E06 */

    uint32_t pointerChanged; /* 0x00E38E40 */
    uint32_t buttonStateChanged; /* 0x00E38E38 */
    int32_t cursorScaleX; /* 0x00E38D9C */
    int32_t cursorScaleY; /* 0x00E38D98 */
    int32_t viewportLeft; /* 0x00E39130 */
    int32_t viewportTop; /* 0x00E39134 */
    int32_t viewportRight; /* 0x00E39138 */
    int32_t viewportBottom; /* 0x00E3913C */
    uint32_t currentTime; /* 0x00E92E0C */
    uint32_t lastPointerChangeTime; /* 0x00E36C8C */
    uint32_t timeSincePointerChange; /* 0x00E38E3C */
} MouseUpdateState;

typedef struct MouseUpdateOperations {
    void *context;
    /* The native code ignores GetCursorPos's return value. This operation
       supplies the resulting point; callers must provide a valid sample. */
    void (*queryCursorPosition)(void *context, /* IAT 0x0056F1CC */
        MousePoint *point);
} MouseUpdateOperations;

typedef enum MouseUpdateStatus {
    MouseUpdateComplete,
    MouseUpdateSignedDivideOverflow
} MouseUpdateStatus;

/* Original entry 0x004CF210. State widths follow the native loads/stores;
   the sound request is issued on the left-button down transition. */
MouseUpdateStatus MouseUpdate(
    MouseUpdateState *state,
    const MouseUpdateOperations *operations,
    SoundEffectRequestState *soundState,
    const SoundEffectRequestOperations *soundOperations);
int32_t MouseInsideRect(int32_t mouseX, int32_t mouseY,
    int32_t x, int32_t y, int32_t width, int32_t height);
