#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "building/Allocation.h"
#include "building/BuildingTypeIds.h"

static void DrawNew(BuildingAllocationContext *c,uint32_t id,uint32_t image)
{
    BuildingRecord *const b=&c->surface->buildings[id];
    b->housePopulation=0;b->distanceFromEntry=0;
    MapPlaceSurfaceSquare(c->surface,(uint16_t)id,b->x,b->y,1,1,image,TerrainFlagBuilding);
}

/* Completed prior BuildingSupport C, native0046CF40. */
void HouseChangeToVacantLots(BuildingAllocationContext *c,
    MapBuildingTilesContext *tiles,int32_t building)
{
    MapSurfaceContext *const s=c->surface;
    BuildingRecord *const b=&s->buildings[building];
    const uint32_t image=s->groups[ImageGroupVacantLot].firstImage;
    b->buildingType=HouseCrudeHut;b->subtype=0;
    if (!b->houseIsMerged) {s->imageIds[b->gridOffset]=image;return;}
    MapClearBuildingTiles(tiles,building,b->x,b->y);
    b->houseIsMerged=0;b->size=1;b->houseSize=1;
    MapPlaceSurfaceSquare(s,(uint16_t)building,b->x,b->y,1,1,image,TerrainFlagBuilding);
    const int32_t x=b->x,y=b->y,x2=(int32_t)((uint32_t)x+1u),y2=(int32_t)((uint32_t)y+1u);
    uint32_t id=(uint32_t)BuildingAllocate(c,*c->currentPlayer,
        (uint32_t)(int32_t)b->buildingType,x2,y,0,0);
    /* Possible original bug: failed allocation still writes/draws record0. */
    DrawNew(c,id,image);
    id=(uint32_t)BuildingAllocate(c,*c->currentPlayer,
        (uint32_t)(int32_t)b->buildingType,x,y2,0,0);DrawNew(c,id,image);
    id=(uint32_t)BuildingAllocate(c,*c->currentPlayer,
        (uint32_t)(int32_t)b->buildingType,x2,y2,0,0);DrawNew(c,id,image);
}
