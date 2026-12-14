#pragma once

#include "ui/ButtonLayout.h"
#include "ui/FrontMenuAction.h"
#include "ui/GenericButtonFocus.h"
#include "ui/GenericButtonInput.h"

typedef struct FrontMenuInputContext {
    GenericButton *buttons;
    GenericButtonFocusState *focusState;
    ButtonLayoutState *layoutState;
    const ButtonLayoutOperations *layoutOperations;
    GenericButtonInputState *inputState;
    FrontMenuActionContext *actionContext;
    int32_t *focusButtonId;
} FrontMenuInputContext;

/* The window-zero input branch of native dispatcher 0x004D8310.
   Call only after the dispatcher has selected the title/front menu window. */
void FrontMenuHandleInput(
    FrontMenuInputContext *context);
