#include "ui/MenuDialog.h"

static void Respond(uint8_t accepted, const MenuDialogState *state,
    const MenuDialogOperations *operations)
{
    *state->accepted = accepted;
    operations->respond(operations->userData);
    *state->redrawRequested = 1;
    *state->currentWindowId = *state->returnWindowId;
}

void MenuDialogAccept(const MenuDialogState *state,
    const MenuDialogOperations *operations)
{
    Respond(1, state, operations);
}

void MenuDialogReject(const MenuDialogState *state,
    const MenuDialogOperations *operations)
{
    Respond(0, state, operations);
}
