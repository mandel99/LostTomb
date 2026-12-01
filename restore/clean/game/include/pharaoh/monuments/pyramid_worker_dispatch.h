#ifndef PHARAOH_MONUMENTS_PYRAMID_WORKER_DISPATCH_H
#define PHARAOH_MONUMENTS_PYRAMID_WORKER_DISPATCH_H
#include <stdint.h>
typedef struct PharaohPyramidWorkerDispatchContext {
    const int32_t *pyramid_style; /* 0x005E4EF4 */
    void *user_data;
    int32_t (*assign_worker)(void *, int32_t arg1, int32_t arg2, int32_t walker,
        int32_t mode); /* 0x004EFE30 */
} PharaohPyramidWorkerDispatchContext;
int32_t pharaoh_pyramid_assign_worker_mode1(const PharaohPyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker); /* 0x004F0190 */
int32_t pharaoh_pyramid_assign_worker_mode0(const PharaohPyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker); /* 0x004F01C0 */
int32_t pharaoh_pyramid_dispatch_worker_mode0(const PharaohPyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker); /* 0x004BC480 */
#endif
