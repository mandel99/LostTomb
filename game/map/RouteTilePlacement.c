#include "map/FootprintFlags.h"
#include "map/TerrainFlags.h"
#include "map/RouteTilePlacement.h"

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}

static void SetTile(const RouteTilePlacementContext *c,
    int32_t x,int32_t y,int32_t alternate,int32_t set,uint32_t mask)
{
    MapSurfaceContext *const s=c->surface;
    if(MapGridIsInside(s->geometry,
        SignedBits((uint32_t)*c->worldX+(uint32_t)x),
        SignedBits((uint32_t)*c->worldY+(uint32_t)y))==0) return;
    const uint32_t origin=(uint32_t)s->map->origin;
    const uint32_t tile=origin+(uint32_t)y*228u+(uint32_t)x;
    const uint32_t flags=s->map->terrain[tile];
    if((flags&mask)==0) ++*c->placedCount;
    s->map->terrain[tile]=set==1?flags|mask:flags&~mask;
    s->propertyFlags[tile]&=(uint8_t)~FootprintPreviewCleared;

    uint32_t left=(uint32_t)x-1u,top=(uint32_t)y-1u;
    uint32_t width=3,height=3;
    if(SignedBits(left)<0){width=left+3u;left=0;}
    else if(SignedBits(left+3u)>s->map->width)
        width=(uint32_t)s->map->width-left;
    if(SignedBits(top)<0){height=top+3u;top=0;}
    else if(SignedBits(top+3u)>s->map->height)
        height=(uint32_t)s->map->height-top;
    const uint32_t endX=left+width,endY=top+height;
    *s->scanY=SignedBits(top);
    *s->currentTile=origin+top*228u+left;
    if(SignedBits(top)<SignedBits(endY)) do {
        *s->scanX=SignedBits(left);
        if(SignedBits(left)<SignedBits(endX)) do {
            const uint32_t current=*s->currentTile;
            const uint32_t currentFlags=s->map->terrain[current];
            if((currentFlags&mask)!=0 && (currentFlags&(TerrainFlagWater|TerrainFlagBuilding))==0){
                if(mask==64u){
                    MapAdjacentTerrainAny(s->adjacent,
                        s->map->terrain,current,TerrainFlagRoad|TerrainFlagSubmergedRoad);
                    MapAdjacentAddGatehouseFlags(s);
                    MapSetRoadImage(s);
                }else if((s->propertyFlags[current]&128u)==0){
                    MapAdjacentChannelFlags(s);
                    MapSetChannelImage(s,alternate);
                }
            }
            *s->scanX=SignedBits((uint32_t)*s->scanX+1u);
            *s->currentTile+=1u;
        }while(*s->scanX<SignedBits(endX));
        *s->scanY=SignedBits((uint32_t)*s->scanY+1u);
        *s->currentTile+=228u-width;
    }while(*s->scanY<SignedBits(endY));
    MapRefreshSurroundingEmpty(s,SignedBits(left),
        SignedBits(top),SignedBits(width));
}

void MapSetRoadTile(const RouteTilePlacementContext *c,
    int32_t x,int32_t y,int32_t set)
{
    SetTile(c,x,y,0,set,TerrainFlagRoad);
}

void MapSetCanalTile(const RouteTilePlacementContext *c,
    int32_t x,int32_t y,int32_t alternate,int32_t set)
{
    SetTile(c,x,y,alternate,set,TerrainFlagCanal);
}
