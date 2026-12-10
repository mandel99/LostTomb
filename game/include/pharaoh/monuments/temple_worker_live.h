#ifndef PHARAOH_TEMPLE_WORKER_LIVE_H
#define PHARAOH_TEMPLE_WORKER_LIVE_H
#include "pharaoh/building/allocation.h"
#include "pharaoh/building/construction_load.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/monuments/pyramid_tile_query.h"
typedef struct PharaohTempleWorkerLive {
    const PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    const int32_t *style,*temple_types,*temple_offsets; /* 005F5D08 offsets */
    const int32_t *grid_origin,*map_width,*map_height,*current_player;
    const int32_t *target_cell,*target_kind; /* 0x00EAAE90/8C */
    PharaohMapSurfaceContext *surface;
    PharaohBuildingAllocationContext *allocation;
    PharaohConstructionLoadContext *construction;
    PharaohSceneRouting *routing;
    const uint32_t *terrain;
    const int16_t *building_ids;
    uint8_t *noncitizen;
} PharaohTempleWorkerLive;
void pharaoh_pyramid_temple_worker_live(const PharaohTempleWorkerLive *,int32_t,int32_t,uint8_t); /* 0x004EEF10 */
#endif
