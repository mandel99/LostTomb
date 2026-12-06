#ifndef PHARAOH_MONUMENTS_PYRAMID_BLOCK_WORK_LIVE_H
#define PHARAOH_MONUMENTS_PYRAMID_BLOCK_WORK_LIVE_H
#include "pharaoh/monuments/pyramid_workers.h"
#include "pharaoh/monuments/pyramid_images.h"
#include "pharaoh/monuments/pyramid_demolition.h"
typedef struct PharaohPyramidBlockWorkContext {
    PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    const int32_t *pyramid_style; /* 0x005E4EF4 */
    const int32_t *build_delay_a,*build_delay_b,*remove_delay; /* 0x005E4EE8, 0x005E4EEC, 0x005E4EF0 */
    const int32_t *view_orientation; /* 0x00BCA2E0 */
    const uint8_t *style_one_layer_flags; /* 0x005E68D8, six bytes per size */
    const int32_t *pyramid_parts,*mastaba_parts; /* 0x0056F7D8, 0x0056F7EC */
    const PharaohPyramidWorkSegment *work_segments; /* 0x005F5CA8, six rows read by 0x004F2190 */
    PharaohPyramidSummaryContext *summary;
    PharaohPyramidWorkerSelectionContext *selection;
    PharaohMonumentWorkerMotionContext *motion;
    PharaohPyramidImageContext *image;
    const PharaohPyramidDemolitionContext *demolition;
} PharaohPyramidBlockWorkContext;
/* 0x004EEB60 */
void pharaoh_pyramid_block_work_tick_live(const PharaohPyramidBlockWorkContext *c,int32_t part,int32_t walker);
#endif
