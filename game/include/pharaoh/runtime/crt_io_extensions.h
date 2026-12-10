#ifndef PHARAOH_RUNTIME_CRT_IO_EXTENSIONS_H
#define PHARAOH_RUNTIME_CRT_IO_EXTENSIONS_H
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_lowio.h"
typedef struct PharaohCrtEnvironmentContext {
    char **raw_block; /* 0x01266400 */
    char ***environment; /* 0x01266458 */
    uint32_t *startup_flag; /* 0x01266A84 */
    uint32_t *ready; /* 0x01266A80 */
    PharaohCrtHeapAllocContext *heap;
    void (*initialize)(void); /* 0x00569BF5 */
    void (*fatal)(int32_t); /* 0x005630E0, must not return on failure */
} PharaohCrtEnvironmentContext;
void pharaoh_crt_environment_build(const PharaohCrtEnvironmentContext *); /* 0x00567994 */
typedef struct PharaohCrtFileReadContext {
    PharaohCrtLowioRecord *const *blocks; /* 0x01266960 */
    const PharaohCrtLowioRecord *invalid_descriptor; /* 0x00604E70 */
    void (*allocate_buffer)(PharaohCrtFileLeaf *); /* 0x0056917B */
    int32_t (*read_bytes)(uint32_t,uint8_t *,int32_t); /* 0x005660ED */
} PharaohCrtFileReadContext;
uint32_t pharaoh_crt_file_refill(const PharaohCrtFileReadContext *,PharaohCrtFileLeaf *); /* 0x00566014 */
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohCrtFileLeaf,buffer_size)==0x18,"native FILE buffer size offset");
#endif
typedef struct PharaohCrtHandlerFrame {
    uint32_t native_00,native_04;
    void *function_info; /* +08 */
    void *registration; /* +0C */
    uint32_t flags; /* +10 */
} PharaohCrtHandlerFrame;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohCrtHandlerFrame,flags)==0x10,"handler frame flags offset");
#endif
typedef uint32_t (*PharaohCrtFrameHandler)(void *,void *,void *,void *,void *,uint32_t,void *,uint8_t); /* 0x0056389A */
uint32_t pharaoh_crt_frame_handler_forward(PharaohCrtFrameHandler handler,void *exception,void *frame,void *cpu,void *dispatch,void *info); /* 0x00561554: last explicit argument is incoming EAX */
uint32_t pharaoh_crt_frame_handler_from_frame(PharaohCrtFrameHandler handler,void *exception,PharaohCrtHandlerFrame *frame,void *cpu); /* 0x005615DE */
#endif
