#ifndef PHARAOH_RUNTIME_DUAL_BUFFER_RELEASE_H
#define PHARAOH_RUNTIME_DUAL_BUFFER_RELEASE_H
#include "pharaoh/runtime/crt_heap_alloc.h"
typedef struct PharaohDualBuffer {
    uint32_t native_00;
    void *first; /* +04 */
    void *second; /* +08 */
    uint32_t first_size; /* +0C, semantic name tentative */
    uint32_t second_size; /* +10 */
} PharaohDualBuffer;
void pharaoh_dual_buffer_release(PharaohCrtHeapAllocContext *heap, PharaohDualBuffer *buffer); /* 0x004CBD70 */
#endif
