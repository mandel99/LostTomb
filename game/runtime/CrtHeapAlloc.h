#pragma once

#include <stddef.h>
#include <stdint.h>

#include "runtime/CrtNewHandlerDispatch.h"
#include "runtime/CrtSmallHeapFree.h"

/* CRT heap globals beyond the small-heap free context
   (indGroupDefer 0x01266A68, pHeaderScan 0x01266A6C, pHeaderDefer 0x01266A70,
   header count 0x01266A74, header list 0x01266A78, process heap 0x01266A7C). */
typedef struct CrtHeapAllocContext {
    CrtSmallHeapFreeContext *heap;
    uint32_t *headerCapacity;                 /* 0x01266A64 */
    const uint32_t *smallThreshold;           /* 0x00604C54 */
    const int32_t *newMode;                   /* 0x0126647C */
    /* _pnhHeap: the state's only member overlays the handler cell. */
    const CrtNewHandlerState *newHandler; /* 0x01266480 */
} CrtHeapAllocContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void *CrtMalloc(CrtHeapAllocContext *c, size_t size);                         /* 0x00561B68 */
void *CrtNewHandlerMalloc(CrtHeapAllocContext *c, size_t size,
    int32_t newMode);                                                                         /* 0x00561B7A */
void *CrtHeapAllocate(CrtHeapAllocContext *c, uint32_t size);                /* 0x00561BA6 */
void *CrtOperatorNew(CrtHeapAllocContext *c, uint32_t size);                 /* 0x00561A1D */
void CrtFree(CrtHeapAllocContext *c, void *allocation);                       /* 0x00561A2B */
void *CrtCalloc(CrtHeapAllocContext *c, uint32_t count, uint32_t size);       /* 0x00563129 */
void *CrtRealloc(CrtHeapAllocContext *c, void *allocation, uint32_t size);    /* 0x005645A0 */
void *CrtSmallHeapAlloc(CrtHeapAllocContext *c, uint32_t size);             /* 0x005657BB */
CrtSmallHeapState *CrtSmallHeapNewRegion(CrtHeapAllocContext *c);   /* 0x00565AC4 */
int32_t CrtSmallHeapNewGroup(CrtSmallHeapState *header);                   /* 0x00565B75 */
