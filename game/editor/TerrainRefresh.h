#pragma once
#include "map/SurfaceTiles.h"
#include "map/SurfaceImageTables.h"
#include "runtime/CityView.h"

typedef struct EditorTerrainContext {
    MapSurfaceContext *surface;
    const CityViewContext *view;
    uint8_t *elevation; /* 0x00AB623C BYTE grid, distinct from the 0x00AC2D4C height */
    const uint32_t *selectedElevation; /* 0x00BC96CC, shared with construction begin */
    MapImageContextRecord *waterAuxiliary; /* 0x005CA958, 48 records */
    MapImageContextRecord *elevationAuxiliary; /* 0x005CBDC8, 14 records */
} EditorTerrainContext;

void EditorTerrainBindImageTables(EditorTerrainContext *c,
    SurfaceImageTables *tables);
void MapRefreshChannelsAll(MapSurfaceContext *c);
void EditorElevationRaiseTile(EditorTerrainContext *c,int32_t x,int32_t y);
void EditorElevationLowerTile(EditorTerrainContext *c,int32_t x,int32_t y);
void EditorElevationSmoothPass(EditorTerrainContext *c);
void EditorElevationSmoothAll(EditorTerrainContext *c);
void EditorRefreshClear(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshTrees(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshWater(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshShrub(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshRockKind(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshDune(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshMeadow(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshMarsh(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshFloodplain(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshRoad(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshCanal(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void EditorRefreshElevation(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
