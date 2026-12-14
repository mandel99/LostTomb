#pragma once
#include "runtime/CrtHeapAlloc.h"
typedef struct DualBuffer {
    uint32_t native00;
    void *first; /* +04 */
    void *second; /* +08 */
    uint32_t firstSize; /* +0C, semantic name tentative */
    uint32_t secondSize; /* +10 */
} DualBuffer;
void DualBufferRelease(CrtHeapAllocContext *heap, DualBuffer *buffer); /* 0x004CBD70 */
