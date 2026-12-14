#include "runtime/PendingUiState.h"

int32_t PendingUiStateCommit(const PendingUiState *state)
{
    int32_t selector;
    int32_t valueA;
    int32_t valueB;
    int32_t valueC;
    uint8_t redrawStatus;

    selector = *state->pendingSelector;
    if (selector < 1) {
        return 0;
    }

    valueA = *state->pendingValueA;
    valueB = *state->pendingValueB;
    valueC = *state->pendingValueC;
    redrawStatus = *state->redrawStatus;

    *state->publishedValueA = valueA;
    *state->pendingSelector = 0;
    *state->publishedValueB = valueB;
    *state->publishedValueC = valueC;
    if (redrawStatus == 0) {
        *state->redrawStatus = 2;
    }
    return 1;
}
