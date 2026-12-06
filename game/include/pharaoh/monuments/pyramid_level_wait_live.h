#ifndef PHARAOH_PYRAMID_LEVEL_WAIT_LIVE_H
#define PHARAOH_PYRAMID_LEVEL_WAIT_LIVE_H
#include "pharaoh/monuments/pyramid_construction.h"
#include "pharaoh/monuments/stages.h"
typedef struct PharaohPyramidLevelWaitLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *grid_start; /* 0x00BCA2D8 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const uint32_t *pyramid_style; /* 0x005E4EF4 */
    const PharaohPyramidSpecialStageTable *regular_tables; /* 0x005F6CD0 */
    const PharaohPyramidSpecialStageTable *style_five_tables; /* 0x005F6D58 */
    PharaohPyramidConstructionContext *construction;
} PharaohPyramidLevelWaitLive;
uint8_t pharaoh_pyramid_level_wait_live(PharaohPyramidLevelWaitLive *c,int32_t walker_id); /* 0x004F4440 */
#endif
