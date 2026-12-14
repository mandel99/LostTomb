#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "map/ConstructionRegionImages.h"
#include "SurfaceRefreshInternal.h"

typedef struct Region { int32_t left,top,columns,rows; } Region;
static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static Region Clip(const MapSurfaceContext *c,int32_t x,int32_t y,int32_t size)
{
    Region r={Add(x,-1),Add(y,-1),size,size};
    if(r.left<0){r.columns=Add(r.left,size);r.left=0;}
    else if(Add(r.left,size)>c->map->width)r.columns=Add(c->map->width,-r.left);
    if(r.top<0){r.rows=Add(r.top,size);r.top=0;}
    else if(Add(r.top,size)>c->map->height)r.rows=Add(c->map->height,-r.top);
    return r;
}

static uint32_t WallCell(MapSurfaceContext *c)
{
    MapAdjacentTerrainAny(c->adjacent,c->map->terrain,
        (int32_t)*c->currentTile,TerrainFlagWall);
    MapAdjacentFlagsInvert(c->adjacent);
    (void)SurfaceMatch(c,c->wallContext,48,-1,0);
    uint32_t sprite=c->selection->orientationOffset+c->groups[ImageGroupIrrigationDitch].firstImage+
        c->selection->frame;
    uint32_t tile=*c->currentTile;
    const uint8_t edge=c->edgeFlags[tile];
    c->imageIds[tile]=sprite;
    const uint8_t properties=c->propertyFlags[tile];
    c->edgeFlags[tile]=(uint8_t)(edge|0x40u);
    c->propertyFlags[tile]=(uint8_t)(properties&0xf0u);
    /* The existing native0047E000/0047E750 owners test gatehouse0x8000
     * neighbors and add wall0x4000 neighbors to their raw DWORD flags. */
    if(MapAdjacentFloodplainCardinals(c->adjacent,c->map->terrain,
            (int32_t)*c->currentTile)){
        MapAdjacentAddCanalFlags(c->adjacent,c->map->terrain,
            (int32_t)*c->currentTile);
        if(SurfaceMatch(c,c->wallGatehouseContext,15,-1,0)){
            sprite=c->selection->orientationOffset+c->groups[ImageGroupIrrigationDitch].firstImage+
                c->selection->frame;
            tile=*c->currentTile;c->imageIds[tile]=sprite;
        }else ActorWalkingNoOperation();
    }else ActorWalkingNoOperation();
    const int32_t y=*c->scanY,x=*c->scanX;
    MapRefreshSurroundingEmpty(c,x,y,1);
    return *c->currentTile;
}

void MapRefreshWallRegion(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t size)
{
    const Region r=Clip(c,x,y,size);
    const int32_t right=Add(r.left,r.columns),bottom=Add(r.top,r.rows);
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)r.top*228u+(uint32_t)r.left;
    *c->scanY=r.top;*c->currentTile=tile;
    if(r.top>=bottom)return;
    int32_t row,column;
    do{
        *c->scanX=r.left;
        if(r.left<right)do{
            const uint32_t flags=c->map->terrain[tile];
            if((flags&TerrainFlagWall) && !(flags&TerrainFlagBuilding))tile=WallCell(c);
            column=Add(*c->scanX,1);++tile;
            *c->scanX=column;*c->currentTile=tile;
        }while(column<right);
        row=Add(*c->scanY,1);*c->scanY=row;row=*c->scanY;
        tile+=228u-(uint32_t)r.columns;*c->currentTile=tile;
    }while(row<bottom);
}

void MapRefreshRoadSquare(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t size)
{
    const Region r=Clip(c,x,y,size);
    const int32_t right=Add(r.left,r.columns),bottom=Add(r.top,r.rows);
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)r.top*228u+(uint32_t)r.left;
    *c->scanY=r.top;*c->currentTile=tile;
    if(r.top>=bottom)return;
    int32_t row,column;
    do{
        *c->scanX=r.left;
        if(r.left<right)do{
            const uint32_t flags=c->map->terrain[tile];
            if((flags&TerrainFlagRoad) && !(flags&(TerrainFlagWater|TerrainFlagBuilding))){
                MapAdjacentTerrainAny(c->adjacent,c->map->terrain,
                    (int32_t)*c->currentTile,TerrainFlagRoad|TerrainFlagSubmergedRoad);
                MapAdjacentAddGatehouseFlags(c);
                MapSetRoadImage(c);tile=*c->currentTile;
            }
            column=Add(*c->scanX,1);++tile;
            *c->scanX=column;*c->currentTile=tile;
        }while(column<right);
        row=Add(*c->scanY,1);tile+=228u-(uint32_t)r.columns;
        *c->scanY=row;*c->currentTile=tile;
    }while(row<bottom);
}
