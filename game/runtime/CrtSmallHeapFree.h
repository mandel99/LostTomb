#pragma once

#include "runtime/CrtHeapResize.h"

typedef struct CrtSmallHeapFreeContext {
    uint32_t *deferredGroupIndex;                             /* 0x01266A68 */
    uint32_t *headerScanStart;                             /* 0x01266A6C */
    CrtSmallHeapState **deferredHeader; /* 0x01266A70 */
    uint32_t *headerCount;                            /* 0x01266A74 */
    uint32_t *headerList;                            /* 0x01266A78 */
    void **processHeap;                        /* 0x01266A7C */
} CrtSmallHeapFreeContext;

void CrtSmallHeapFree(CrtSmallHeapFreeContext *context,
    CrtSmallHeapState *heap, void *allocation);
void CrtHeapFree(CrtSmallHeapFreeContext *context,
    void *allocation);
