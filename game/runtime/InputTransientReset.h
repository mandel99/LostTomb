#pragma once

#include <stdint.h>

typedef struct InputTransientResetState {
    /* Native DWORD store is observed only here; its meaning is unresolved. */
    uint32_t unclassifiedDword; /* 0x00E38DFC */
    uint8_t mouseLeftDoubleClicked; /* 0x00E38E02 */
    uint8_t mouseRightDoubleClicked; /* 0x00E38DF6 */
} InputTransientResetState;

/* Original entry 0x004CF1F0. Stores are kept in native order. */
void InputTransientReset(
    InputTransientResetState *state);
