#include "editor/TerrainRefresh.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "map/Moisture.h"

void EditorTerrainBindImageTables(EditorTerrainContext *c,
    SurfaceImageTables *tables)
{
    MapSurfaceBindImageTables(c->surface,tables);
    c->waterAuxiliary=tables->waterAuxiliary;
    c->elevationAuxiliary=tables->elevationAuxiliary;
}

/* Native0047BD30. Reload the live dimensions before the real region update. */
void MapRefreshChannelsAll(MapSurfaceContext *c)
{
    uint32_t height=(uint32_t)c->map->height,width=(uint32_t)c->map->width;
    MapUpdateChannelImages(c,0,0,(int32_t)(width-1u),(int32_t)(height-1u));
}

/* Complete typed reuse, native0x00478D40. */
void EditorRefreshClear(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshEmptyRegion(c->surface,x0,y0,x1,y1,0,0);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshRoadRegion(c->surface,(int32_t)((uint32_t)x0-1u),(int32_t)((uint32_t)y0-1u),(int32_t)((uint32_t)x1+1u),(int32_t)((uint32_t)y1+1u));
  MapUpdateChannelImages(c->surface,(int32_t)((uint32_t)x0-1u),(int32_t)((uint32_t)y0-1u),(int32_t)((uint32_t)x1+1u),(int32_t)((uint32_t)y1+1u));
  MapRefreshMeadow(c->surface,x0,y0,x1,y1);
  return;
}

/* Complete typed reuse, native0x00478E10. */
void EditorRefreshTrees(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshTrees(c->surface,x0,y0,x1,y1);
  return;
}

/* Complete typed reuse, native0x00478EA0. */
void EditorRefreshWater(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshRoadRegion(c->surface,(int32_t)((uint32_t)x0-1u),(int32_t)((uint32_t)y0-1u),(int32_t)((uint32_t)x1+1u),(int32_t)((uint32_t)y1+1u));
  MapUpdateChannelImages(c->surface,(int32_t)((uint32_t)x0-1u),(int32_t)((uint32_t)y0-1u),(int32_t)((uint32_t)x1+1u),(int32_t)((uint32_t)y1+1u));
  return;
}

/* Complete typed reuse, native0x00478F40. */
void EditorRefreshShrub(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  ActorWalkingNoOperation();
  return;
}

/* Complete typed reuse, native0x00478FD0. */
void EditorRefreshRockKind(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  return;
}

/* Complete typed reuse, native0x00479060. */
void EditorRefreshDune(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDunes(c->surface);
  return;
}

/* Complete typed reuse, native0x004790E0. */
void EditorRefreshMeadow(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshMeadow(c->surface,x0,y0,x1,y1);
  return;
}

/* Complete typed reuse, native0x00479170. */
void EditorRefreshMarsh(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  return;
}

/* Complete typed reuse, native0x00479200. */
void EditorRefreshFloodplain(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshEmptyRegion(c->surface,x0,y0,x1,y1,0,0);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshRoadRegion(c->surface,(int32_t)((uint32_t)x0-1u),(int32_t)((uint32_t)y0-1u),(int32_t)((uint32_t)x1+1u),(int32_t)((uint32_t)y1+1u));
  MapUpdateChannelImages(c->surface,(int32_t)((uint32_t)x0-1u),(int32_t)((uint32_t)y0-1u),(int32_t)((uint32_t)x1+1u),(int32_t)((uint32_t)y1+1u));
  return;
}

/* Complete typed reuse, native0x004792B0. */
void EditorRefreshRoad(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshRoads(c->surface);
  return;
}

/* Complete typed reuse, native0x00479340. */
void EditorRefreshCanal(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->surface->faultContext,0x11);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshWater(c->surface,(int32_t)((uint32_t)x0-1u),(int32_t)((uint32_t)y0-1u),(int32_t)((uint32_t)x1+1u),(int32_t)((uint32_t)y1+1u),1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshDuneRegion(c->surface,x0,y0,x1,y1);
  MapRefreshChannelsAll(c->surface);
  return;
}

/* Complete typed reuse, native0x00479510. */
void EditorRefreshElevation(EditorTerrainContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
  MapImageContextReset(c->surface->waterContext,0x30);
  MapImageContextReset(c->waterAuxiliary,0x30);
  MapImageContextReset(c->surface->bankContext,0x18);
  MapImageContextReset(c->elevationAuxiliary,0xe);
  MapImageContextReset(c->surface->faultContext,0x11);
  (void)*(volatile const int32_t *)&c->surface->map->height;(void)*(volatile const int32_t *)&c->surface->map->width;ActorWalkingNoOperation();
  MapRefreshWater(c->surface,x0,y0,x1,y1,1);
  MapRefreshMarshland(c->surface,x0,y0,x1,y1);
  MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
  MapRefreshTrees(c->surface,x0,y0,x1,y1);
  MapRefreshMeadow(c->surface,x0,y0,x1,y1);
  ActorWalkingNoOperation();
  MapRefreshFaults(c->surface,x0,y0,x1,y1);
  MapRefreshRocks(c->surface);
  MapRefreshEmptyRegion(c->surface,x0,y0,x1,y1,0,0);
  return;
}
