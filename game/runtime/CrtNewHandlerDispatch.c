#include "runtime/CrtNewHandlerDispatch.h"

uint32_t CrtInvokeNewHandler(
    const CrtNewHandlerState *state, uint32_t requestedBytes)
{
    if (state->handler != 0 && state->handler(requestedBytes) != 0) {
        return 1;
    }
    return 0;
}
