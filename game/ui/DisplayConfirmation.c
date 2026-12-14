#include "ui/DisplayConfirmation.h"
#include "ui/WindowIds.h"

/* Complete C translation of Pharaoh.exe 0x00402DA0. */
void DisplayConfirmationOpen(
    DisplayConfirmationState *state,
    DisplayConfirmationClock clock,
    void *clockUserData)
{
    if (state->currentDisplayMode > state->confirmedDisplayMode &&
        state->currentDisplayMode > 1) {
        state->openedTick = clock(clockUserData);
        state->previousWindow = state->currentWindow;
        state->currentWindow = WindowDisplayConfirm;
        state->redrawRequested = 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00402DE0. */
void DisplayConfirmationTimeout(
    DisplayConfirmationState *state,
    DisplayConfirmationPostMessage postMessage,
    void *postUserData)
{
    (void)postMessage(postUserData, state->mainWindow,
                       0x100u, 0x76u, 0);
    state->redrawRequested = 1;
    state->currentWindow = (uint8_t)state->previousWindow;
}

/* Complete C translation of Pharaoh.exe 0x00402E10. */
void DisplayCheckButtonOk(DisplayConfirmationState *state)
{
    state->confirmedDisplayMode = state->currentDisplayMode;
    state->currentWindow = (uint8_t)state->previousWindow;
    state->redrawRequested = 1;
}
