#pragma once

#include "building/ConstructionUndo.h"
#include "map/TerrainQueries.h"
#include "scenario/SceneRouting.h"

typedef struct WallTilePlacementContext {
    MapSurfaceContext *surface;
    uint32_t *placedCount; /* 0x00BC971C */
    uint32_t *upgradeCredit; /* 0x00BC9718 */
    const int32_t *basePrice; /* 0x00705F94 */
    const int32_t *firstUpgradePrice; /* 0x007078E4 */
} WallTilePlacementContext;

typedef struct WallConstructionContext {
    const WallTilePlacementContext *tiles;
    const ConstructionUndoContext *backup;
    uint8_t *cleared; /* 0x00AE8E7C, BYTE grid */
    const ConstructionEntryPoints *entryPoints;
    SceneRouting *routing;
    uint8_t *mapChanged; /* 0x00E38DCA */
} WallConstructionContext;

/* Whole native0047AD20, logicalvoid. Genuine mutable image-context tables and
 * cursor/selection/adjacency scratch must share the live surface backing. */
void MapSetConstructionWallTile(
    const WallTilePlacementContext *,int32_t x,int32_t y,
    uint32_t place,uint32_t mask);
/* Whole native00475220. mode0 commits; other values still perform placement
 * and its real local image refresh but skip the final routing rebuild. */
void ConstructionPlaceWallStrip(
    const WallConstructionContext *,int32_t mode,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2,uint32_t mask);
