#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"
#include "map/Moisture.h"
#include "core/StaticObjects.h"

uint8_t MapExtendFloodplain(MapSurfaceContext *c,int32_t xIn,int32_t yIn)
{
    uint32_t x=(uint32_t)xIn,y=(uint32_t)yIn,left=x-1u,right,width,top=y-1u,bottom,step,cell,row,col,flags,changed=0;
    width=(c->map->width);right=width;if((int32_t)left<0)left=0;if((int32_t)right>=(int32_t)(x+1u))right=x+1u;
    bottom=(c->map->height);if((int32_t)top<0)top=0;if((int32_t)bottom>=(int32_t)(y+1u))bottom=y+1u;
    step=(*c->borderSize)-right+width+left-1u;cell=(c->map->origin)+top*228u+left;
    if((int32_t)top<=(int32_t)bottom)for(row=top;;++row){
        if((int32_t)left<=(int32_t)right){
            col=left;
            do{
                flags=c->map->terrain[cell];
                if(!(flags&(TerrainFlagWater|TerrainFlagFloodplain))&&!(uint8_t)MapTerrainMaskHasOpenCorner(c->map->terrain,cell,TerrainFlagWater|TerrainFlagFloodplain,1)){
                    flags=c->map->terrain[cell];c->map->terrain[cell]=(flags&(~TerrainMaskSurfaceKinds|TerrainFlagFloodplain|TerrainFlagMonumentFloor))|TerrainFlagFloodplain;changed=1;
                    MapRefreshPaintedRegion(c,(int32_t)col,(int32_t)row,2);MapExtendFloodplain(c,(int32_t)col,(int32_t)row);
                }
                ++col;++cell;
            }while((int32_t)col<=(int32_t)right);
        }
        cell+=step;if((int32_t)(row+1u)>(int32_t)bottom)break;
    }
    return (uint8_t)changed;
}

uint8_t MapRemoveBlockedFloodplain(MapSurfaceContext *c,int32_t xIn,int32_t yIn)
{
    uint32_t x=(uint32_t)xIn,y=(uint32_t)yIn,left=x-1u,right,width,top=y-1u,bottom,step,cell,row,col,flags,changed=0;
    width=(c->map->width);right=width;if((int32_t)left<0)left=0;if((int32_t)right>=(int32_t)(x+1u))right=x+1u;
    bottom=(c->map->height);if((int32_t)top<0)top=0;if((int32_t)bottom>=(int32_t)(y+1u))bottom=y+1u;
    step=(*c->borderSize)-right+width+left-1u;cell=(c->map->origin)+top*228u+left;
    if((int32_t)top>(int32_t)bottom)return 0;
    for(row=top;;++row){
        if((int32_t)left<=(int32_t)right){
            col=left;
            do{
                flags=c->map->terrain[cell];
                if(flags&TerrainFlagFloodplain){
                    c->map->terrain[cell]=flags&~(uint32_t)TerrainFlagFloodplain;changed=1;MapRefreshPaintedRegion(c,(int32_t)col,(int32_t)row,1);
                    flags=c->map->terrain[cell];if(flags&TerrainMaskFloodplainObstacle)MapRemoveBlockedFloodplain(c,(int32_t)col,(int32_t)row);
                }
                ++col;++cell;
            }while((int32_t)col<=(int32_t)right);
        }
        cell+=step;if((int32_t)(row+1u)>(int32_t)bottom)break;
    }
    return (uint8_t)changed;
}

uint8_t MapTrimFloodplainSpurs(MapSurfaceContext *c,int32_t x,int32_t y)
{
    uint32_t offset=(c->map->origin),cell=offset+(uint32_t)y*228u+(uint32_t)x,next,flags;int32_t Direction,relative,nx,ny;
    if(c->map->terrain[cell]&TerrainFlagFloodplain)return 0;
    Direction=MapTerrainLeastConnectedNeighbor(c->map->terrain,cell,TerrainFlagFloodplain);if(!Direction)return 0;
    do{
        next=cell+(uint32_t)Direction;offset=(c->map->origin);flags=c->map->terrain[next];c->map->terrain[next]=(flags&~(uint32_t)TerrainFlagFloodplain)|TerrainFlagGroundwater;
        relative=(int32_t)(next-offset);nx=relative%228;ny=relative/228;
        MapTrimFloodplainSpurs(c,nx,ny);MapRefreshPaintedRegion(c,nx,ny,1);Direction=MapTerrainLeastConnectedNeighbor(c->map->terrain,cell,TerrainFlagFloodplain);
    }while(Direction);
    return 1;
}

void MapNormalizeFloodplainRegion(MapSurfaceContext *c,int32_t xmin,int32_t ymin,int32_t xmax,int32_t ymax)
{
    uint32_t left=(uint32_t)xmin,top=(uint32_t)ymin,right=(uint32_t)xmax,bottom=(uint32_t)ymax;
    uint32_t width,height,step,cell,row,column,flags;
    if(xmin<0)left=0;if(ymin<0)top=0;
    width=(c->map->width);if(((int32_t)(right))>=((int32_t)(width)))right=width-1u;
    height=(c->map->height);if(((int32_t)(bottom))>=((int32_t)(height)))bottom=height-1u;
    step=width-right+left-1u;cell=(c->map->origin)+top*228u+left;
    for(row=top;((int32_t)(row))<=((int32_t)(bottom));++row){
        for(column=left;((int32_t)(column))<=((int32_t)(right));++column,++cell){
            flags=c->map->terrain[cell];
            if(flags&TerrainFlagWater)(void)NativeReturnZeroByte();
            else if(flags&TerrainFlagFloodplain)(void)MapExtendFloodplain(c,((int32_t)(column)),((int32_t)(row)));
            else if(flags&TerrainMaskFloodplainObstacle)(void)MapRemoveBlockedFloodplain(c,((int32_t)(column)),((int32_t)(row)));
            else (void)MapTrimFloodplainSpurs(c,((int32_t)(column)),((int32_t)(row)));
        }
        cell+=(*c->borderSize)+step;
    }
}

void MapNormalizeFloodplainAll(MapSurfaceContext *c)
{
    uint32_t bottom=(c->map->height)-1u,right=(c->map->width)-1u;
    MapNormalizeFloodplainRegion(c,0,0,(int32_t)right,(int32_t)bottom);
}

void MapRefreshPaintedRegion(MapSurfaceContext *c,int32_t xIn,int32_t yIn,int32_t radiusIn)
{
    uint32_t x=(uint32_t)xIn,y=(uint32_t)yIn,r=(uint32_t)radiusIn;
    uint32_t right=(c->map->width),left=x-r,top=y-r,bottom;
    if((int32_t)left<0)left=0;if((int32_t)right>=(int32_t)(x+r))right=x+r;
    bottom=(c->map->height);if((int32_t)top<0)top=0;if((int32_t)bottom>=(int32_t)(y+r))bottom=y+r;
    MapRefreshWater(c,(int32_t)left,(int32_t)top,(int32_t)right,(int32_t)bottom,1);
    MapRefreshMarshland(c,(int32_t)left,(int32_t)top,(int32_t)right,(int32_t)bottom);
    MapRefreshFaults(c,(int32_t)left,(int32_t)top,(int32_t)right,(int32_t)bottom);
    MapRefreshRocks(c);
    MapRefreshDuneRegion(c,(int32_t)left,(int32_t)top,(int32_t)right,(int32_t)bottom);
    MapRefreshEmptyRegion(c,(int32_t)left,(int32_t)top,(int32_t)right,(int32_t)bottom,0,1);
    MapRefreshFloodplain(c,(int32_t)left,(int32_t)top,(int32_t)right,(int32_t)bottom);
    MapRefreshRoadRegion(c,(int32_t)(left-1u),(int32_t)(top-1u),(int32_t)(right+1u),(int32_t)(bottom+1u));
    MapUpdateChannelImages(c,(int32_t)(left-1u),(int32_t)(top-1u),(int32_t)(right+1u),(int32_t)(bottom+1u));
    MapRefreshMeadow(c,(int32_t)left,(int32_t)top,(int32_t)right,(int32_t)bottom);
}
