#pragma once
#include <stdint.h>
typedef struct PyramidWorkerDispatchContext {
    const int32_t *pyramidStyle; /* 0x005E4EF4 */
    void *userData;
    int32_t (*assignWorker)(void *, int32_t arg1, int32_t arg2, int32_t walker,
        int32_t mode); /* 0x004EFE30 */
} PyramidWorkerDispatchContext;
int32_t PyramidAssignWorkerMode1(const PyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker); /* 0x004F0190 */
int32_t PyramidAssignWorkerMode0(const PyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker); /* 0x004F01C0 */
int32_t PyramidDispatchWorkerMode0(const PyramidWorkerDispatchContext *c,
    int32_t arg1, int32_t arg2, int32_t walker); /* 0x004BC480 */
