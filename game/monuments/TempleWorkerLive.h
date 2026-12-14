#pragma once
#include "building/Allocation.h"
#include "building/ConstructionLoad.h"
#include "map/SurfaceTiles.h"
#include "scenario/SceneRouting.h"
#include "walker/RecordQueries.h"
#include "monuments/PyramidTileQuery.h"
typedef struct TempleWorkerLive {
    const BuildingTypeRecord *buildings;
    WalkerQueryRecord *walkers;
    const int32_t *style,*templeTypes,*templeOffsets; /* 005F5D08 offsets */
    const int32_t *gridOrigin,*mapWidth,*mapHeight,*currentPlayer;
    const int32_t *targetCell,*targetKind; /* 0x00EAAE90/8C */
    MapSurfaceContext *surface;
    BuildingAllocationContext *allocation;
    ConstructionLoadContext *construction;
    SceneRouting *routing;
    const uint32_t *terrain;
    const int16_t *buildingIds;
    uint8_t *noncitizen;
} TempleWorkerLive;
void PyramidTempleWorkerLive(const TempleWorkerLive *,int32_t,int32_t,uint8_t); /* 0x004EEF10 */
