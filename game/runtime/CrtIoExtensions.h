#pragma once
#include <stddef.h>
#include <stdint.h>
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtLowio.h"
typedef struct CrtEnvironmentContext {
    char **rawBlock; /* 0x01266400 */
    char ***environment; /* 0x01266458 */
    uint32_t *startupFlag; /* 0x01266A84 */
    uint32_t *ready; /* 0x01266A80 */
    CrtHeapAllocContext *heap;
    void (*initialize)(void); /* 0x00569BF5 */
    void (*fatal)(int32_t); /* 0x005630E0, must not return on failure */
} CrtEnvironmentContext;
void CrtEnvironmentBuild(const CrtEnvironmentContext *); /* 0x00567994 */
typedef struct CrtFileReadContext {
    CrtLowioRecord *const *blocks; /* 0x01266960 */
    const CrtLowioRecord *invalidDescriptor; /* 0x00604E70 */
    void (*allocateBuffer)(CrtFileLeaf *); /* 0x0056917B */
    int32_t (*readBytes)(uint32_t,uint8_t *,int32_t); /* 0x005660ED */
} CrtFileReadContext;
uint32_t CrtFileRefill(const CrtFileReadContext *,CrtFileLeaf *); /* 0x00566014 */
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(CrtFileLeaf,bufferSize)==0x18,"native FILE buffer size offset");
#endif
typedef struct CrtHandlerFrame {
    uint32_t native00,native04;
    void *functionInfo; /* +08 */
    void *registration; /* +0C */
    uint32_t flags; /* +10 */
} CrtHandlerFrame;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(CrtHandlerFrame,flags)==0x10,"handler frame flags offset");
#endif
typedef uint32_t (*CrtFrameHandler)(void *,void *,void *,void *,void *,uint32_t,void *,uint8_t); /* 0x0056389A */
uint32_t CrtFrameHandlerForward(CrtFrameHandler handler,void *exception,void *frame,void *cpu,void *dispatch,void *info); /* 0x00561554: last explicit argument is incoming EAX */
uint32_t CrtFrameHandlerFromFrame(CrtFrameHandler handler,void *exception,CrtHandlerFrame *frame,void *cpu); /* 0x005615DE */
