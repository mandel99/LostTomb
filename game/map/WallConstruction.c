#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "map/WallConstruction.h"
#include "building/ConstructionCommitSupport.h"
#include "core/MemoryStrings.h"
#include "SurfaceRefreshInternal.h"

static int32_t WallAdd(int32_t a,int32_t b)
{ return (int32_t)((uint32_t)a+(uint32_t)b); }

static int32_t WallClamp(int32_t value,int32_t last)
{
    const int32_t v=value<last?value:last;
    return v<0?0:v;
}

static int32_t WallMagnitude(uint32_t value)
{
    const uint32_t sign=0u-(value>>31);
    return (int32_t)((value^sign)-sign);
}

void MapSetConstructionWallTile(
    const WallTilePlacementContext *c,int32_t x,int32_t y,
    uint32_t place,uint32_t mask)
{
    MapSurfaceContext *s=c->surface;
    const int32_t wx=WallAdd(s->geometry->diamondXMin,x);
    const int32_t wy=WallAdd(s->geometry->diamondYMin,y);
    if ((uint8_t)MapGridIsInside(s->geometry,wx,wy)==0) return;
    const uint32_t origin=(uint32_t)s->map->origin;
    uint32_t cell=origin+(uint32_t)y*228u+(uint32_t)x;
    if (place==1) {
        const uint32_t flags=s->map->terrain[cell],old=flags&TerrainMaskAnyWall;
        if (old!=mask) {
            uint32_t credit=0;
            if (old==TerrainFlagWall) credit=(uint32_t)(*c->basePrice/2);
            else if (old==TerrainMaskBrickWall && mask==TerrainMaskStoneWall)
                credit=(uint32_t)(*c->firstUpgradePrice/2);
            ++*c->placedCount;
            *c->upgradeCredit+=credit;
        }
        s->map->terrain[cell]=(flags&~TerrainMaskAnyWall)|mask;
    } else s->map->terrain[cell]&=~TerrainMaskAnyWall;
    s->propertyFlags[cell]&=0xefu;
    int32_t left=WallAdd(x,-1),top=WallAdd(y,-1),columns=3,rows=3;
    if (left<0) {columns=WallAdd(left,3);left=0;}
    else if (WallAdd(left,3)>s->map->width)
        columns=(int32_t)((uint32_t)s->map->width-(uint32_t)left);
    if (top<0) {rows=WallAdd(top,3);top=0;}
    else if (WallAdd(top,3)>s->map->height)
        rows=(int32_t)((uint32_t)s->map->height-(uint32_t)top);
    *s->scanY=top;
    cell=origin+(uint32_t)top*228u+(uint32_t)left;
    *s->currentTile=cell;
    const int32_t bottom=WallAdd(top,rows),right=WallAdd(left,columns);
    if (top>=bottom) return;
    int32_t row=top;
    do {
        *s->scanX=left;
        int32_t column=left;
        if (left<right) do {
            const uint32_t flags=s->map->terrain[cell];
            if ((flags&TerrainFlagWall)!=0 && (flags&TerrainFlagBuilding)==0) {
                MapAdjacentTerrainAny(s->adjacent,s->map->terrain,
                    (int32_t)*s->currentTile,TerrainFlagWall);
                MapAdjacentFlagsInvert(s->adjacent);
                (void)SurfaceMatch(s,s->wallContext,48,-1,0);
                uint32_t image=s->selection->frame+s->groups[ImageGroupIrrigationDitch].firstImage+
                    s->selection->orientationOffset;
                cell=*s->currentTile;
                const uint8_t edge=s->edgeFlags[cell];
                s->imageIds[cell]=image;
                const uint8_t properties=s->propertyFlags[cell];
                s->edgeFlags[cell]=(uint8_t)(edge|0x40u);
                s->propertyFlags[cell]=(uint8_t)(properties&0xf0u);
                if (MapAdjacentFloodplainCardinals(s->adjacent,
                    s->map->terrain,(int32_t)*s->currentTile)!=0) {
                    MapAdjacentAddCanalFlags(s->adjacent,
                        s->map->terrain,(int32_t)*s->currentTile);
                    if (SurfaceMatch(s,s->wallGatehouseContext,15,-1,0)!=0) {
                        image=s->selection->frame+s->groups[ImageGroupIrrigationDitch].firstImage+
                            s->selection->orientationOffset;
                        cell=*s->currentTile;s->imageIds[cell]=image;
                    } else ActorWalkingNoOperation();
                } else ActorWalkingNoOperation();
                row=*s->scanY;column=*s->scanX;
                MapRefreshSurroundingEmpty(s,column,row,1);
                cell=*s->currentTile;
            }
            column=WallAdd(*s->scanX,1);
            ++cell;*s->scanX=column;*s->currentTile=cell;
        } while (column<right);
        row=WallAdd(*s->scanY,1);*s->scanY=row;
        cell+=228u-(uint32_t)columns;*s->currentTile=cell;
    } while (row<bottom);
}

void ConstructionPlaceWallStrip(
    const WallConstructionContext *c,int32_t mode,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2,uint32_t mask)
{
    MapSurfaceContext *s=c->tiles->surface;
    MemoryCopyForwardWords64(c->backup->savedTerrain,
        s->map->terrain,0x32c40);
    MemoryCopyForwardWords64(c->backup->savedBytes[0],
        c->cleared,0xcb10);
    MapRestoreFreeTileImages(s,c->backup->savedImages);
    const int32_t lastX=WallAdd(s->map->width,-1);
    const int32_t lastY=WallAdd(s->map->height,-1);
    x1=WallClamp(x1,lastX);y1=WallClamp(y1,lastY);
    x2=WallClamp(x2,lastX);y2=WallClamp(y2,lastY);
    int32_t swap;
    if (WallMagnitude((uint32_t)y2-(uint32_t)y1)<
        WallMagnitude((uint32_t)x2-(uint32_t)x1)) {
        if (y1<y2) {const int32_t next=WallAdd(y1,1);if(next<=y2)y2=next;}
        else if(y2<y1){const int32_t next=WallAdd(y1,-1);if(y2<=next)y2=next;}
    } else if(x1<x2){const int32_t next=WallAdd(x1,1);if(next<=x2)x2=next;}
    else if(x2<x1){const int32_t next=WallAdd(x1,-1);if(x2<=next)x2=next;}
    if(x2<x1){swap=x1;x1=x2;x2=swap;}
    if(y2<y1){swap=y1;y1=y2;y2=swap;}
    *c->tiles->placedCount=0;
    const uint32_t tail=(uint32_t)s->map->width-(uint32_t)x2+(uint32_t)x1-1u;
    uint32_t cell=(uint32_t)s->map->origin+(uint32_t)y1*228u+(uint32_t)x1;
    for(int32_t y=y1;y<=y2;y=WallAdd(y,1)) {
        for(int32_t x=x1;x<=x2;x=WallAdd(x,1)) {
            if((s->map->terrain[cell]&(TerrainMaskObstacle|TerrainFlagBuilding|TerrainFlagRoad|TerrainFlagCanal|TerrainFlagAccessRamp|TerrainFlagFloodplain))==0 &&
                (s->floodTiles[cell]==NULL ||
                    s->floodTiles[cell]->isFloodplain!=0)) {
                const int32_t wx=WallAdd(s->geometry->diamondXMin,x);
                const int32_t wy=WallAdd(s->geometry->diamondYMin,y);
                if((uint8_t)MapGridIsInside(s->geometry,wx,wy)!=0 &&
                    (uint8_t)ConstructionAreaHasEntryPoint(
                        c->entryPoints,x,y,x,y)==0 &&
                    s->blockedGrid[cell]==0) {
                    *s->currentTile=cell;
                    MapSetConstructionWallTile(c->tiles,x,y,1,mask);
                }
            }
            ++cell;
        }
        cell+=(uint32_t)*s->borderSize+tail;
    }
    if(mode==0) {
        MapRoutingUpdateCitizenRect(c->routing,x1,y1,x2,y2,1);
        MapRoutingUpdateLandNoncitizenRect(c->routing,x1,y1,x2,y2);
        MapRoutingInitializeWalls(c->routing);
        *c->mapChanged=1;
    }
}
