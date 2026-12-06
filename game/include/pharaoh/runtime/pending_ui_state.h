#ifndef PHARAOH_RUNTIME_PENDING_UI_STATE_H
#define PHARAOH_RUNTIME_PENDING_UI_STATE_H

#include <stdint.h>

typedef struct PharaohPendingUiState {
    int32_t *pending_selector;       /* 0x00D3A6E4 */
    const int32_t *pending_value_a;  /* 0x00D3A6BC */
    const int32_t *pending_value_b;  /* 0x00D3A6B8 */
    const int32_t *pending_value_c;  /* 0x00D3A6B4 */
    int32_t *published_value_a;      /* 0x00D3B130 */
    int32_t *published_value_b;      /* 0x00D3B13C */
    int32_t *published_value_c;      /* 0x00D3B138 */
    uint8_t *redraw_status;          /* 0x00E38DCA */
} PharaohPendingUiState;

/* Typed translation of native pending-state commit 0x004CA930. */
int32_t pharaoh_pending_ui_state_commit(const PharaohPendingUiState *state);

#endif
