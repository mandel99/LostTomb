#pragma once

#include <stdint.h>

typedef int32_t (*CrtNewHandler)(uint32_t requestedBytes);

typedef struct CrtNewHandlerState {
    CrtNewHandler handler;
} CrtNewHandlerState;

/* Complete typed leaf translation of native 0x005653D0. */
uint32_t CrtInvokeNewHandler(
    const CrtNewHandlerState *state, uint32_t requestedBytes);
