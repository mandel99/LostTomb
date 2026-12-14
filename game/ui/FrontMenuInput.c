#include "ui/FrontMenuInput.h"

enum { FrontMenuButtonCount = MenuButtonCount };

void FrontMenuHandleInput(
    FrontMenuInputContext *context)
{
    MenuRect bounds[FrontMenuButtonCount];
    int32_t focus;

    for (int32_t index = 0; index < FrontMenuButtonCount; ++index) {
        context->buttons[index].leftAction =
            FrontMenuDispatchAction;
        context->buttons[index].rightAction =
            FrontMenuIgnoreSecondaryAction;
        context->buttons[index].trigger =
            GenericButtonTriggerPress;
        context->buttons[index].primaryParameter = index;
        context->buttons[index].secondaryParameter = 0;
        bounds[index] = context->buttons[index].bounds;
    }

    context->actionContext->state->inputState = context->inputState;
    context->inputState->actionContext = context->actionContext;

    focus = GenericRectsGetFocus(
        context->inputState->originX, context->inputState->originY,
        bounds, FrontMenuButtonCount,
        context->inputState->cursorX, context->inputState->cursorY,
        context->focusState);
    *context->focusButtonId = UiLayoutButtons(
        context->layoutState, context->layoutOperations,
        context->inputState->originX, context->inputState->originY,
        context->buttons, FrontMenuButtonCount, focus);
    (void)GenericButtonsHandleMouse(context->inputState,
        context->buttons, FrontMenuButtonCount);
}
