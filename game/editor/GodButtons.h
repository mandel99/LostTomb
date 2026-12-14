#pragma once

#include <stdint.h>

typedef struct EditorGodState {
    int32_t buttonParameter; /* 0x00D3B198 */
    uint16_t *godStatus; /* 0x007848E2 */
    uint16_t *templeComplex; /* 0x00784DB0 */
    uint8_t *redrawRequested; /* 0x00E38DCA */
} EditorGodState;

/* Complete typed translations of native callback entries 0x00409150 and
   0x004091B0. WORD wrap, signed comparison and repeated reload semantics are
   retained from the pinned EXE. */
void EditorToggleTempleComplex(EditorGodState *state);
void EditorNextGodStatus(EditorGodState *state);
