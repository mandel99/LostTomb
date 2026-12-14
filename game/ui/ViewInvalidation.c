#include "ui/ViewInvalidation.h"

void ViewInvalidateIfEditing(ViewState *state)
{
    if (state->layoutEditActive != 0) {
        state->redrawRequest = RedrawAll;
    }
}
