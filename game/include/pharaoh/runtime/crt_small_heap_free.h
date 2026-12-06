#ifndef PHARAOH_RUNTIME_CRT_SMALL_HEAP_FREE_H
#define PHARAOH_RUNTIME_CRT_SMALL_HEAP_FREE_H

#include "pharaoh/runtime/crt_heap_resize.h"

typedef struct PharaohCrtSmallHeapFreeContext {
    uint32_t *word_01266a68;                             /* 0x01266A68 */
    uint32_t *word_01266a6c;                             /* 0x01266A6C */
    PharaohCrtSmallHeapState **heap_state_list_01266a70; /* 0x01266A70 */
    uint32_t *dword_01266a74;                            /* 0x01266A74 */
    uint32_t *dword_01266a78;                            /* 0x01266A78 */
    void **process_heap_01266a7c;                        /* 0x01266A7C */
} PharaohCrtSmallHeapFreeContext;

void pharaoh_crt_small_heap_free(PharaohCrtSmallHeapFreeContext *context,
    PharaohCrtSmallHeapState *heap, void *allocation);
void pharaoh_crt_heap_free(PharaohCrtSmallHeapFreeContext *context,
    void *allocation);

#endif
