#include "runtime/MouseUpdate.h"

#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"

#include <stdint.h>

enum {
    MouseDragAnchorState = 1,
    MouseDraggingState = 2,
    MouseDragThreshold = 0x32,
    MouseLeftButtonMask = 1,
    MouseRightButtonMask = 2,
    MouseLeftSoundEffectSlot = 0
};

static int32_t SignedDwordFromBits(uint32_t bits)
{
    if ((bits & UINT32_C(0x80000000)) != 0) {
        return (int32_t)((int64_t)bits - INT64_C(0x100000000));
    }
    return (int32_t)bits;
}

static int32_t WrapAdd(int32_t left, int32_t right)
{
    return SignedDwordFromBits((uint32_t)left + (uint32_t)right);
}

static int32_t WrapSubtract(int32_t left, int32_t right)
{
    return SignedDwordFromBits((uint32_t)left - (uint32_t)right);
}

static int16_t WrapToSignedWord(int32_t value)
{
    const uint16_t bits = (uint16_t)(uint32_t)value;
    if (bits > INT16_MAX) {
        return (int16_t)((int32_t)bits - INT32_C(0x10000));
    }
    return (int16_t)bits;
}

MouseUpdateStatus MouseUpdate(
    MouseUpdateState *state,
    const MouseUpdateOperations *operations,
    SoundEffectRequestState *soundState,
    const SoundEffectRequestOperations *soundOperations)
{
    MousePoint cursorPosition;

    operations->queryCursorPosition(operations->context, &cursorPosition);
    state->cursorScreenX = cursorPosition.x;
    state->cursorScreenY = cursorPosition.y;
    if (state->cursorSampleEnabled != 0) {
        state->cursorSampleX = WrapToSignedWord(cursorPosition.x);
        state->cursorSampleY = WrapToSignedWord(cursorPosition.y);
    }

    if (state->dragState == MouseDragAnchorState) {
        if (WrapAdd(state->dragAnchorX, MouseDragThreshold) <
            state->logicalX) {
            state->dragState = MouseDraggingState;
        }
        if (state->logicalX <
            WrapSubtract(state->dragAnchorX, MouseDragThreshold)) {
            state->dragState = MouseDraggingState;
        }
        if (WrapAdd(state->dragAnchorY, MouseDragThreshold) <
            state->logicalY) {
            state->dragState = MouseDraggingState;
        }
        if (state->logicalY <
            WrapSubtract(state->dragAnchorY, MouseDragThreshold)) {
            state->dragState = MouseDraggingState;
        }
    }

    state->previousLogicalX = state->logicalX;
    state->previousRightButtonDown = state->rightButtonDown;
    state->previousLogicalY = state->logicalY;
    state->previousLeftButtonDown = state->leftButtonDown;
    state->pointerChanged = 0;

    const int32_t viewportWidth =
        WrapSubtract(state->viewportRight, state->viewportLeft);
    const int32_t viewportHeight =
        WrapSubtract(state->viewportBottom, state->viewportTop);
    const PercentageScaleResult xScale = ScaleValueToPercent(
        state->cursorScaleX, viewportWidth);
    if (xScale.status != PercentageScaleValue) {
        return MouseUpdateSignedDivideOverflow;
    }
    const PercentageScaleResult yScale = ScaleValueToPercent(
        state->cursorScaleY, viewportHeight);
    if (yScale.status != PercentageScaleValue) {
        return MouseUpdateSignedDivideOverflow;
    }

    state->logicalX = AdjustByPercentage(
        (int32_t)state->cursorSampleX, xScale.value);
    state->logicalY = AdjustByPercentage(
        (int32_t)state->cursorSampleY, yScale.value);

    state->rightButtonDown =
        (state->rawButtonBits & MouseRightButtonMask) != 0;
    state->buttonStateChanged = 0;
    state->leftButtonDown = 0;
    state->leftButtonPressed = 0;
    state->leftButtonReleased = 0;
    state->rightButtonPressed = 0;
    state->rightButtonReleased = 0;
    if ((state->rawButtonBits & MouseLeftButtonMask) != 0) {
        state->leftButtonDown = 1;
    }

    if (state->previousLogicalX != state->logicalX) {
        state->pointerChanged = 1;
    }
    if (state->previousLogicalY == state->logicalY) {
        if (state->pointerChanged == 0) {
            state->timeSincePointerChange =
                state->currentTime - state->lastPointerChangeTime;
        }
    } else {
        state->pointerChanged = 1;
    }
    if (state->pointerChanged != 0) {
        state->lastPointerChangeTime = state->currentTime;
        state->timeSincePointerChange = 0;
    }

    if (state->leftButtonDown != state->previousLeftButtonDown) {
        state->pointerChanged = 1;
        state->buttonStateChanged = 1;
        if (state->leftButtonDown != 0) {
            state->leftButtonPressed = state->leftButtonDown;
            SoundEffectRequest(
                soundState, soundOperations, MouseLeftSoundEffectSlot);
        } else {
            state->leftButtonReleased = 1;
        }
    }

    if (state->rightButtonDown != state->previousRightButtonDown) {
        state->pointerChanged = 1;
        state->buttonStateChanged = 1;
        if (state->rightButtonDown != 0) {
            state->rightButtonAuxiliary = 0;
            state->rightButtonPressed = state->rightButtonDown;
            return MouseUpdateComplete;
        }
        state->rightButtonReleased = 1;
    }

    state->rightButtonAuxiliary = 0;
    return MouseUpdateComplete;
}

/* Complete C translation of Pharaoh.exe 0x004CF620. */
int32_t MouseInsideRect(int32_t mouseX, int32_t mouseY,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    const int32_t right = (int32_t)((uint32_t)x + (uint32_t)width);
    const int32_t bottom = (int32_t)((uint32_t)y + (uint32_t)height);
    return x <= mouseX && mouseX < right &&
        y <= mouseY && mouseY < bottom;
}
