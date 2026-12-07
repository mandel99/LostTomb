#ifndef PHARAOH_RUNTIME_INPUT_TRANSIENT_RESET_H
#define PHARAOH_RUNTIME_INPUT_TRANSIENT_RESET_H

#include <stdint.h>

typedef struct PharaohInputTransientResetState {
    /* Native DWORD store is observed only here; its meaning is unresolved. */
    uint32_t unclassified_dword; /* 0x00E38DFC */
    uint8_t mouse_left_double_clicked; /* 0x00E38E02 */
    uint8_t mouse_right_double_clicked; /* 0x00E38DF6 */
} PharaohInputTransientResetState;

/* Original entry 0x004CF1F0. Stores are kept in native order. */
void pharaoh_input_transient_reset(
    PharaohInputTransientResetState *state);

#endif
