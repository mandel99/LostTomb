#pragma once

#include <stdint.h>

typedef struct PendingUiState {
    int32_t *pendingSelector;       /* 0x00D3A6E4 */
    const int32_t *pendingValueA;  /* 0x00D3A6BC */
    const int32_t *pendingValueB;  /* 0x00D3A6B8 */
    const int32_t *pendingValueC;  /* 0x00D3A6B4 */
    int32_t *publishedValueA;      /* 0x00D3B130 */
    int32_t *publishedValueB;      /* 0x00D3B13C */
    int32_t *publishedValueC;      /* 0x00D3B138 */
    uint8_t *redrawStatus;          /* 0x00E38DCA */
} PendingUiState;

/* Typed translation of native pending-state commit 0x004CA930. */
int32_t PendingUiStateCommit(const PendingUiState *state);
