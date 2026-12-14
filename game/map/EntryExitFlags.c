#include "assets/ImageGroups.h"
#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"

static int32_t MarkerFacing(const MapSurfaceContext *c,int32_t x,int32_t y)
{
    if(!x)return 2;
    if(x==(int32_t)((uint32_t)c->map->width-1u))return 6;
    if(!y)return 0;
    return y==(int32_t)((uint32_t)c->map->height-1u)?4:-1;
}
static void PlaceMarker(MapSurfaceContext *c,int32_t x,int32_t y,int32_t facing,
    uint32_t imageOffset,int32_t *flagX,int32_t *flagY,int32_t *flagTile)
{
    if(facing<0)return;
    const int32_t excluded=(int32_t)((uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x);
    MapAreaCursor cursor={c->areaX,c->areaY,c->areaOffset};
    for(int32_t radius=1;radius<10;++radius){
        const int32_t found=MapFindFreeTerrain(c->map,x,y,1,radius,excluded,&cursor);
        if(found)break;
    }
    *flagX=*c->areaX;*flagY=*c->areaY;
    const uint32_t tile=(uint32_t)c->map->origin+(uint32_t)*flagY*228u+(uint32_t)*flagX;
    *flagTile=(int32_t)tile;c->map->terrain[tile]|=TerrainFlagRock;
    int32_t direction=(int32_t)(*c->buildingOrientation+(uint32_t)facing);
    if(direction>7)direction-=8;
    c->imageIds[tile]=c->groups[ImageGroupEntryExitFlags].firstImage+imageOffset+(uint32_t)(direction/2);
}

/* Native0047D870: removal clears the full native mask, not just rock bit2.
 * A failed radius1..9 search still publishes its final coordinates in EXE. */
void MapUpdateEntryExitFlags(MapSurfaceContext *c,int32_t remove)
{
    if(remove){
        const uint32_t origin=(uint32_t)c->map->origin;
        const uint32_t entry=origin+(uint32_t)*c->entryY*228u+(uint32_t)*c->entryX;
        c->map->terrain[entry]&=~TerrainMaskAnyRock;
        const uint32_t exit=origin+(uint32_t)*c->exitY*228u+(uint32_t)*c->exitX;
        c->map->terrain[exit]&=~TerrainMaskAnyRock;return;
    }
    const int32_t entryFacing=MarkerFacing(c,*c->scenarioEntryX,*c->scenarioEntryY);
    const int32_t exitFacing=MarkerFacing(c,*c->scenarioExitX,*c->scenarioExitY);
    PlaceMarker(c,*c->scenarioEntryX,*c->scenarioEntryY,entryFacing,0,
        c->entryX,c->entryY,c->entryTile);
    PlaceMarker(c,*c->scenarioExitX,*c->scenarioExitY,exitFacing,4,
        c->exitX,c->exitY,c->exitTile);
}

/* Native0047E5C0. Only the four cardinal DWORD slots can be added. */
void MapAdjacentAddGatehouseFlags(MapSurfaceContext *c)
{
    static const int32_t offsets[4]={-228,1,228,-1};
    const uint32_t tile=*c->currentTile;
    for(uint32_t side=0;side<4;++side){
        const uint32_t neighbor=tile+(uint32_t)offsets[side];
        if(!(c->map->terrain[neighbor]&TerrainFlagGatehouse))continue;
        const BuildingRecord *b=&c->buildings[c->buildingIds[neighbor]];
        const uint16_t type=b->buildingType;
        if((type==MudGatehouse || type==BrickGatehouse || type==Gatehouse || type==MudGatehouseUp || type==BrickGatehouseUp || type==GatehouseUp) &&
            (uint16_t)b->subtype==(side&1u?2u:1u))c->adjacent[side*2u]=1;
    }
}
