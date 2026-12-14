#include "ui/GenericButtonInput.h"

#include <stdint.h>

enum { ClearDragActionOnTriggeredHold = 0 };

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

static int ButtonContainsCursor(const GenericButtonInputState *state,
                                  const GenericButton *button)
{
    const int32_t left = WrapAdd(state->originX, button->bounds.left);
    const int32_t right = WrapAdd(state->originX, button->bounds.right);
    const int32_t top = WrapAdd(state->originY, button->bounds.top);
    const int32_t bottom = WrapAdd(state->originY, button->bounds.bottom);

    return left <= state->cursorX && state->cursorX < right &&
        top <= state->cursorY && state->cursorY < bottom;
}

static void ActivateButton(GenericButtonInputState *state,
                            GenericButton *button)
{
    button->activated = 1;
    state->selectedPrimaryParameter = button->primaryParameter;
    state->selectedSecondaryParameter = button->secondaryParameter;
}

int32_t GenericButtonsHandleMouse(
    GenericButtonInputState *state,
    GenericButton *buttons,
    int32_t buttonCount)
{
    int32_t index;

    for (index = 0; index < buttonCount; ++index) {
        GenericButton *const button = &buttons[index];
        int invokeLeft = 0;
        int invokeRight = 0;

        if (!ButtonContainsCursor(state, button)) {
            continue;
        }

        switch (button->trigger) {
        case GenericButtonTriggerPress:
            if (state->leftPressed != 0 || state->leftDoubleClick != 0) {
                invokeLeft = 1;
            } else if (state->rightPressed != 0) {
                invokeRight = 1;
            } else {
                continue;
            }
            break;

        case GenericButtonTriggerRelease:
            if (state->leftReleased != 0) {
                invokeLeft = 1;
            } else if (state->rightReleased != 0) {
                invokeRight = 1;
            } else {
                continue;
            }
            break;

        case GenericButtonTriggerLeftPress:
            if (state->leftPressed == 0 && state->leftDoubleClick == 0) {
                continue;
            }
            invokeLeft = 1;
            break;

        case GenericButtonTriggerHold:
            if (state->leftDown == 0) {
                if (state->leftPressed != 0 || state->leftDoubleClick != 0) {
                    state->clearDragAction =
                        ClearDragActionOnTriggeredHold;
                } else if (state->rightDown == 0) {
                    if (state->rightPressed == 0 &&
                        state->rightDoubleClick == 0) {
                        continue;
                    }
                    state->clearDragAction =
                        ClearDragActionOnTriggeredHold;
                } else if (state->rightPressed != 0 ||
                           state->rightDoubleClick != 0) {
                    state->clearDragAction =
                        ClearDragActionOnTriggeredHold;
                } else if (state->holdActionEnabled == 0) {
                    continue;
                }
            } else if (state->leftPressed != 0 ||
                       state->leftDoubleClick != 0 ||
                       state->rightPressed != 0 ||
                       state->rightDoubleClick != 0) {
                state->clearDragAction =
                    ClearDragActionOnTriggeredHold;
            } else if (state->holdActionEnabled == 0) {
                continue;
            }

            if (state->leftDown != 0) {
                invokeLeft = 1;
            } else if (state->rightDown != 0) {
                invokeRight = 1;
            }
            break;

        default:
            continue;
        }

        ActivateButton(state, button);
        if (invokeLeft != 0) {
            button->leftAction(state->actionContext);
        } else if (invokeRight != 0) {
            button->rightAction(state->actionContext);
        }
        return index + 1;
    }

    return 0;
}
