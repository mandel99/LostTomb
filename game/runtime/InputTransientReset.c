#include "runtime/InputTransientReset.h"

void InputTransientReset(
    InputTransientResetState *state)
{
    state->unclassifiedDword = UINT32_C(0);
    state->mouseLeftDoubleClicked = UINT8_C(0);
    state->mouseRightDoubleClicked = UINT8_C(0);
}
