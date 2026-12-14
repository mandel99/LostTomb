#pragma once

#include "runtime/CrtHeapResize.h"

typedef struct CrtSmallHeapFreeContext {
    uint32_t *word01266a68;                             /* 0x01266A68 */
    uint32_t *word01266a6c;                             /* 0x01266A6C */
    CrtSmallHeapState **heapStateList01266a70; /* 0x01266A70 */
    uint32_t *dword01266a74;                            /* 0x01266A74 */
    uint32_t *dword01266a78;                            /* 0x01266A78 */
    void **processHeap01266a7c;                        /* 0x01266A7C */
} CrtSmallHeapFreeContext;

void CrtSmallHeapFree(CrtSmallHeapFreeContext *context,
    CrtSmallHeapState *heap, void *allocation);
void CrtHeapFree(CrtSmallHeapFreeContext *context,
    void *allocation);
