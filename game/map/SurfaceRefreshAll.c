#include "SurfaceRefreshInternal.h"

/* Native004DEA50. The two extra argument bundles before faults/trees reach
 * a genuine RET-only child; all meaningful rectangle endpoints are reloaded.
 * Floodplain is intentionally rebuilt twice in its original position. */
void MapRefreshAllTiles(MapSurfaceContext *c)
{
    ActorWalkingNoOperation();
    MapRefreshFaults(c,0,0,c->map->width-1,c->map->height-1);
    MapRefreshRocks(c);
    ActorWalkingNoOperation();
    MapRefreshTrees(c,0,0,c->map->width-1,c->map->height-1);
    MapRefreshGardens(c);
    if(!*c->editorActive)MapUpdateEntryExitFlags(c,0);
    MapRefreshEmptyRegion(c,0,0,c->map->width-1,c->map->height-1,0,0);
    MapRefreshFloodplain(c,0,0,c->map->width-1,c->map->height-1);
    MapRefreshMeadow(c,0,0,c->map->width-1,c->map->height-1);
    MapRefreshMarshland(c,0,0,c->map->width-1,c->map->height-1);
    MapRefreshDunes(c);
    MapRefreshFloodplain(c,0,0,c->map->width-1,c->map->height-1);
    MapRefreshWater(c,0,0,c->map->width-1,c->map->height-1,0);
    MapRefreshRubble(c,0,0,c->map->width-1,c->map->height-1);
    MapRefreshRoads(c);
    MapRefreshPavedRegion(c,0,0,c->map->width-1,c->map->height-1,1);
    MapRefreshCanals(c);
    MapRefreshChannelRegion(c,0,0,c->map->width-1,c->map->height-1,0);
}
