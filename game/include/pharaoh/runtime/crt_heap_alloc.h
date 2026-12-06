#ifndef PHARAOH_RUNTIME_CRT_HEAP_ALLOC_H
#define PHARAOH_RUNTIME_CRT_HEAP_ALLOC_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/runtime/crt_new_handler_dispatch.h"
#include "pharaoh/runtime/crt_small_heap_free.h"

/* CRT heap globals beyond the small-heap free context
   (indGroupDefer 0x01266A68, pHeaderScan 0x01266A6C, pHeaderDefer 0x01266A70,
   header count 0x01266A74, header list 0x01266A78, process heap 0x01266A7C). */
typedef struct PharaohCrtHeapAllocContext {
    PharaohCrtSmallHeapFreeContext *heap;
    uint32_t *header_capacity;                 /* 0x01266A64 */
    const uint32_t *small_threshold;           /* 0x00604C54 */
    const int32_t *new_mode;                   /* 0x0126647C */
    /* _pnhHeap: the state's only member overlays the handler cell. */
    const PharaohCrtNewHandlerState *new_handler; /* 0x01266480 */
} PharaohCrtHeapAllocContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void *pharaoh_crt_malloc(PharaohCrtHeapAllocContext *c, size_t size);                         /* 0x00561B68 */
void *pharaoh_crt_new_handler_malloc(PharaohCrtHeapAllocContext *c, size_t size,
    int32_t new_mode);                                                                         /* 0x00561B7A */
void *pharaoh_crt_heap_allocate(PharaohCrtHeapAllocContext *c, uint32_t size);                /* 0x00561BA6 */
void *pharaoh_crt_operator_new(PharaohCrtHeapAllocContext *c, uint32_t size);                 /* 0x00561A1D */
void pharaoh_crt_free(PharaohCrtHeapAllocContext *c, void *allocation);                       /* 0x00561A2B */
void *pharaoh_crt_calloc(PharaohCrtHeapAllocContext *c, uint32_t count, uint32_t size);       /* 0x00563129 */
void *pharaoh_crt_realloc(PharaohCrtHeapAllocContext *c, void *allocation, uint32_t size);    /* 0x005645A0 */
void *pharaoh_crt_small_heap_alloc(PharaohCrtHeapAllocContext *c, uint32_t size);             /* 0x005657BB */
PharaohCrtSmallHeapState *pharaoh_crt_small_heap_new_region(PharaohCrtHeapAllocContext *c);   /* 0x00565AC4 */
int32_t pharaoh_crt_small_heap_new_group(PharaohCrtSmallHeapState *header);                   /* 0x00565B75 */

#endif
