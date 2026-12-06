#ifndef PHARAOH_MONUMENTS_PYRAMID_ASSIGN_WORKER_H
#define PHARAOH_MONUMENTS_PYRAMID_ASSIGN_WORKER_H
#include "pharaoh/monuments/pyramid_workers.h"
typedef struct PharaohPyramidAssignContext {
    PharaohPyramidConstructionContext *construction;
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const uint8_t *style_one_three_column_rows; /* 0x005E68D8, table used by 0x004EFD90 */
    const PharaohPyramidWorkSelectionEntry (*mastaba_entries)[16]; /* 0x005F5498, stride 0x80 */
} PharaohPyramidAssignContext;
int32_t pharaoh_pyramid_assign_worker(const PharaohPyramidAssignContext *,int32_t unused1,int32_t unused2,int32_t walker,int32_t mode); /* 0x004EFE30 */
int32_t pharaoh_pyramid_assign_worker_callback(void *,int32_t,int32_t,int32_t,int32_t);
#endif
