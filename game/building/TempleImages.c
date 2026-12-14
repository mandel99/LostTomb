#include "map/TerrainFlags.h"
#include "building/TempleImages.h"
#include "map/ConstructionRegionImages.h"
#include "religion/BuildingTypes.h"
#include <stddef.h>
#include "religion/GodIds.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(GatehouseImagePart)==16 &&
    sizeof(TempleDecorationImage)==20 &&
    offsetof(BuildingRecord,prevPartBuildingId)==0x38 &&
    offsetof(BuildingRecord,nextPartBuildingId)==0x3a &&
    offsetof(CityRecord,templeComplexBuildingId)==0x472c,
    "native gatehouse and temple image inputs");

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static uint32_t Image(TempleImageContext *c,uint32_t group)
{return c->surface->groups[group].firstImage;}
static CityRecord *Player(TempleImageContext *c)
{return &c->players[*c->currentPlayer];}

void GatehouseUpdateMap(TempleImageContext *c,int32_t id)
{
    MapSurfaceContext *const s=c->surface;
    const BuildingRecord *const b=&s->buildings[id];
    const int32_t x=b->x,y=b->y;
    int32_t god=CityGodWithStatus(c->godStatus,2);
    if (god==-1) {god=CityGodWithStatus(c->godStatus,1);if(god==-1)god=Osiris;}
    const uint32_t godGroup=c->tables->gateGods[god];
    int32_t view=Add(b->orientation,*s->orientation);
    if (view>=8) view=Add(view,-8);
    const uint32_t bias=view==0 || view==3 || view==4 || view==7;
    for (int32_t part=0;part<4;++part) {
        const GatehouseImagePart *const layout=
            &c->tables->gateParts[c->tables->gateOrder[view][part]];
        int32_t px=x,py=y;
        const uint8_t direction=b->orientation;
        if (direction==WalkerDirectionTop) {px=Add(px,layout->dx);py=Add(py,layout->dy);}
        else if(direction==WalkerDirectionTopRight) {px=Add(px,layout->dy);py=Add(py,layout->dx);}
        uint32_t group=c->tables->gateStyle[part];
        if (group==430) group=godGroup;
        const uint32_t sprite=Image(c,group)+bias;
        const int32_t size=layout->size;
        MapPlaceSurfaceSquare(s,(uint16_t)id,px,py,size,size,
            sprite,layout->onRoad?0x8048u:0x8008u);
    }
    c->refreshWalls(c->wallUserData,x,y,5);
}

void TempleComplexSetTile(TempleImageContext *c,
    int32_t x,int32_t y,uint32_t group,uint32_t imageOffset)
{
    MapSurfaceContext *const s=c->surface;
    if (!MapGridIsInside(s->geometry,
            Add(s->geometry->diamondXMin,x),Add(s->geometry->diamondYMin,y)))return;
    const uint32_t tile=(uint32_t)s->map->origin+(uint32_t)x+(uint32_t)y*228u;
    const uint32_t sprite=Image(c,group)+imageOffset;
    *s->currentTile=tile;
    const uint8_t edge=s->edgeFlags[tile],properties=s->propertyFlags[tile];
    s->imageIds[tile]=sprite;s->edgeFlags[tile]=(uint8_t)(edge|0x40u);
    const int32_t building=Player(c)->templeComplexBuildingId;
    s->canalWater[tile]=0;s->propertyFlags[tile]=(uint8_t)(properties&0xf0u);
    s->buildingIds[tile]=(int16_t)building;s->map->terrain[tile]|=TerrainFlagBuilding;
}

void TempleComplexUpdateDecoration(TempleImageContext *c,int32_t id)
{
    const BuildingRecord *const b=&c->surface->buildings[id];
    const int32_t direction=b->orientation,turn=direction/2;
    const int32_t x=Add(b->x,c->tables->origins[turn][0]);
    const int32_t y=Add(b->y,c->tables->origins[turn][1]);
    const int32_t view=c->tables->views[*c->surface->orientation/2][turn];
    for (int32_t row=0;row<7;++row) for (int32_t column=0;column<13;++column) {
        const TempleDecorationImage *const entry=&c->tables->decoration[row*13+column];
        int32_t px,py;
        if(direction==WalkerDirectionTop){px=Add(x,column);py=Add(y,row);}
        else if(direction==WalkerDirectionRight){px=Add(x,-row);py=Add(y,-column);}
        else if(direction==WalkerDirectionBottom){px=Add(x,-column);py=Add(y,-row);}
        else{px=Add(x,row);py=Add(y,column);}
        const uint32_t group=entry->group;
        if (group!=0) {
            const uint32_t offset=entry->imageOffsets[view==0?0:view==2?1:view==4?2:3];
            TempleComplexSetTile(c,px,py,group,offset);
            MapRefreshSurroundingEmpty(c->surface,px,py,1);
        }
    }
}

void TempleComplexUpdateMap(TempleImageContext *c,
    int32_t id,uint32_t imageOffset)
{
    MapSurfaceContext *const s=c->surface;
    BuildingRecord *b=&s->buildings[id];
    if (b->prevPartBuildingId!=0)return; /* previous part */
    const int32_t direction=b->orientation;
    int32_t current=id,index=0;
    while(current!=0) {
        const int32_t view=*s->orientation;
        const int32_t lateral=direction==WalkerDirectionRight || direction==WalkerDirectionLeft;
        const uint32_t bias=((view==0 || view==4)?lateral:!lateral)?3u:0u;
        const uint32_t group=(uint32_t)c->tables->templeGroups[(direction/2*4+view/2)*3+index];
        uint32_t sprite;
        if (group==571 && TempleUpgradePresent(s->buildings,
                Player(c)->templeComplexBuildingId,1))sprite=Image(c,575)+(bias?3u:2u);
        else if(group==570 && TempleUpgradePresent(s->buildings,
                Player(c)->templeComplexBuildingId,2))sprite=Image(c,575)+(bias?1u:0u);
        else sprite=Image(c,group)+bias+imageOffset;
        b=&s->buildings[current];
        MapPlaceSurfaceSquare(s,(uint16_t)current,b->x,b->y,3,3,sprite,TerrainFlagBuilding);
        current=b->nextPartBuildingId;++index;
    }
    TempleComplexUpdateDecoration(c,id);
}

static void GatehouseImage(void *data,int32_t id)
{GatehouseUpdateMap(data,id);}
static void Temple(void *data,int32_t id,int32_t offset)
{TempleComplexUpdateMap(data,id,(uint32_t)offset);}
void RotatedBindTempleImages(RotatedBuildingOperations *ops,
    TempleImageContext *c)
{
    ops->gatehouse=GatehouseImage;ops->gatehouseUserData=c;
    ops->templeComplex=Temple;ops->templeComplexUserData=c;
}

static void Walls(void *data,int32_t x,int32_t y,int32_t size)
{MapRefreshWallRegion(data,x,y,size);}
void TempleBindWallImages(TempleImageContext *c)
{
    c->wallUserData=c->surface;
    c->refreshWalls=Walls;
}
