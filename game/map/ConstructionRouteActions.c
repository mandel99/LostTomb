#include "map/TerrainFlags.h"
#include "map/ConstructionRouteActions.h"
#include "building/BuildingTypeIds.h"
#include "building/ConstructionCommitSupport.h"
#include "core/MemoryStrings.h"

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}

static void RestoreMap(const ConstructionRouteActionsContext *c)
{
    MapSurfaceContext *const s=c->walk->tiles->surface;
    MemoryCopyForwardWords64(c->backup->savedTerrain,
        s->map->terrain,0x32c40);
    MemoryCopyForwardWords64(c->backup->savedBytes[0],
        c->cleared,0xcb10);
    MapRestoreFreeTileImages(s,c->backup->savedImages);
}

static uint32_t EndpointAllowed(const ConstructionRouteQueries *q,
    uint32_t tile,uint32_t allowBuilding)
{
    const uint32_t flags=q->terrain[tile];
    if(flags&TerrainFlagBuilding){
        if(!allowBuilding) return 0;
        const int32_t id=q->buildingIds[tile];
        if(id==0 || q->buildings[id].buildingType!=Roadblock) return 0;
    }
    return (flags&(TerrainMaskObstacle|TerrainFlagWall))==0;
}

static void NoncitizenRect(const SceneRouting *c,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2)
{
    MapRoutingUpdateLandNoncitizenRect(c,x1,y1,x2,y2);
}

void ConstructionPlaceRoadRoute(
    const ConstructionRouteActionsContext *c,int32_t preview,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2)
{
    RestoreMap(c);
    const ConstructionRouteQueries *const q=c->fill->route->queries;
    const uint32_t origin=(uint32_t)*c->fill->route->mapOrigin;
    *c->walk->tiles->placedCount=0;
    if(!EndpointAllowed(q,origin+(uint32_t)y1*228u+(uint32_t)x1,1)) return;
    if(!EndpointAllowed(q,origin+(uint32_t)y2*228u+(uint32_t)x2,0)) return;
    if(*c->walk->tiles->surface->editorActive){
        if(!MapConstructionDistances(c->fill->route,x1,y1,0)) return;
    }else if(!MapConstructionCheckedDistances(c->fill,x1,y1,0)) return;
    if(!MapPlaceRoutedBuilding(c->walk,x1,y1,x2,y2,0)) return;
    if(preview) return;
    MapRoutingUpdateCitizenRect(c->routing,x1,y1,x2,y2,1);
    NoncitizenRect(c->routing,x1,y1,x2,y2);
    MapRefreshSurroundingEmpty(c->walk->tiles->surface,x1,y1,
        SignedBits((uint32_t)x2-(uint32_t)x1));
    *c->mapChanged=1;
}

void ConstructionPlaceCanalRoute(
    const ConstructionRouteActionsContext *c,int32_t preview,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2)
{
    RestoreMap(c);
    const ConstructionRouteQueries *const q=c->fill->route->queries;
    const uint32_t origin=(uint32_t)*c->fill->route->mapOrigin;
    *c->walk->tiles->placedCount=0;
    if(!EndpointAllowed(q,origin+(uint32_t)y1*228u+(uint32_t)x1,1)) return;
    if(!EndpointAllowed(q,origin+(uint32_t)y2*228u+(uint32_t)x2,1)) return;
    if(*c->walk->tiles->surface->editorActive){
        if(!MapConstructionDistances(c->fill->route,x1,y1,1)) return;
    }else if(!MapConstructionCheckedDistances(c->fill,x1,y1,1)) return;
    if(!MapPlaceRoutedBuilding(c->walk,x1,y1,x2,y2,3)) return;
    if(preview) return;
    if(x1>x2){const int32_t swap=x1;x1=x2;x2=swap;}
    if(y1>y2){const int32_t swap=y1;y1=y2;y2=swap;}
    MapRefreshWater(c->walk->tiles->surface,
        SignedBits((uint32_t)x1-1u),SignedBits((uint32_t)y1-1u),
        SignedBits((uint32_t)x2+1u),SignedBits((uint32_t)y2+1u),1);
    SceneRouting *const r=c->routing;
    MapRoutingUpdateWaterRect(r,x1,y1,x2,y2);
    MapRoutingInitializeCitizen(r);
    NoncitizenRect(r,x1,y1,x2,y2);
    MapRoutingInitializeWalls(r);
    *c->mapChanged=1;
}
