#pragma once
#include "monuments/PyramidWorkers.h"
typedef struct PyramidAssignContext {
    PyramidConstructionContext *construction;
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const uint8_t *styleOneThreeColumnRows; /* 0x005E68D8, table used by 0x004EFD90 */
    const PyramidWorkSelectionEntry (*mastabaEntries)[16]; /* 0x005F5498, stride 0x80 */
} PyramidAssignContext;
int32_t PyramidAssignWorker(const PyramidAssignContext *,int32_t unused1,int32_t unused2,int32_t walker,int32_t mode); /* 0x004EFE30 */
int32_t PyramidAssignWorkerCallback(void *,int32_t,int32_t,int32_t,int32_t);
