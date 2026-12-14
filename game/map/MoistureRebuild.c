#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"
#include "map/Moisture.h"
#include "core/StaticObjects.h"
#include "map/OrientationIds.h"

static uint32_t BoundedGrowth(MapSurfaceContext *c,uint32_t cell,uint32_t value)
{
    FloodTile *object=c->floodTiles[cell];
    if(object&&object->isFloodplain==0)return 100;
    if(c->map->terrain[cell]&TerrainMaskWaterMarshland)return 100;
    return value<128u?value:0;
}

void MapRebuildFertility(MapSurfaceContext *c,int32_t leftIn,int32_t topIn,int32_t rightIn,int32_t bottomIn)
{
    uint32_t left=(uint32_t)leftIn,top=(uint32_t)topIn,right=(uint32_t)rightIn,bottom=(uint32_t)bottomIn;
    uint32_t width,height,saved,step,padding,Climate,limit,offset,cell,row,col,flags,denominator,arg,orientation,variant;
    int32_t water,high,a,b,v,threshold;
    if(leftIn<0)left=0;if(topIn<0)top=0;
    width=(c->map->width);if((int32_t)right>=(int32_t)width)right=width-1u;
    height=(c->map->height);if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    saved=(*c->currentTile);padding=(*c->borderSize);step=padding-right+width+left-1u;
    Climate=((uint8_t)*c->climate);limit=Climate==0?46u:Climate==2?8u:16u;
    offset=(c->map->origin);cell=offset+top*228u+left;
    if((int32_t)top<=(int32_t)bottom)for(row=top;;++row){
        if((int32_t)left<=(int32_t)right){
            col=left;
            do{
                flags=c->map->terrain[cell];
                if(flags&(TerrainFlagWater|TerrainFlagFloodplain|TerrainFlagMarshland)){c->fertility[cell]=0;c->map->terrain[cell]=flags&~(uint32_t)TerrainFlagGroundwater;}
                else{
                    water=MapNearestTerrainRing(c,(int32_t)col,(int32_t)row,TerrainFlagWater,(int32_t)limit);
                    high=MapNearestTerrainRing(c,(int32_t)col,(int32_t)row,TerrainFlagFloodplain|TerrainFlagMarshland,8);
                    if(water<0&&high<0){flags=c->map->terrain[cell];c->map->terrain[cell]=flags&~(uint32_t)TerrainFlagGroundwater;c->fertility[cell]=0;}
                    else{
                        a=0;
                        if(water>=0){
                            threshold=(int32_t)(limit-12u);v=(int32_t)((uint32_t)water-(uint32_t)threshold+1u);denominator=limit;
                            if(water<threshold)water=0;else if(v>=0){water=v;denominator=12;}
                            arg=(uint32_t)water-1u;if((int32_t)arg<=0)arg=0;
                            a=MapFertilityAtDistance((int32_t)arg,(int32_t)denominator);
                        }
                        if(high<0)b=0;
                        else{arg=(uint32_t)high-1u;if((int32_t)arg<=0)arg=0;b=MapFertilityAtDistance((int32_t)arg,8);}
                        if(a>b)b=a;if(b<1)b=1;
                        flags=c->map->terrain[cell];c->map->terrain[cell]=flags|TerrainFlagGroundwater;c->fertility[cell]=(uint8_t)b;
                    }
                }
                ++col;++cell;
            }while((int32_t)col<=(int32_t)right);
        }
        cell+=step;if((int32_t)(row+1u)>(int32_t)bottom)break;
    }
    offset=(c->map->origin);cell=offset+top*228u+left;
    if((int32_t)top<=(int32_t)bottom)for(row=top;;++row){
        if((int32_t)left<=(int32_t)right){
            col=left;
            do{
                if(((uint8_t)c->map->terrain[cell]&TerrainFlagGroundwater)&&MapAdjustMoistureNeighbors(c,cell)){
                    flags=c->map->terrain[cell];orientation=(*c->orientation);
                    c->map->terrain[cell]=flags&~(uint32_t)TerrainFlagMeadow;(*c->orientation)=OrientationTop;
                    SurfaceMatch(c,c->floodplainEdges,26,-1,0);variant=(c->selection->orientationOffset);
                    c->fertility[cell]=variant==14u?100u:(uint8_t)(variant|128u);(*c->orientation)=orientation;
                }
                ++col;++cell;
            }while((int32_t)col<=(int32_t)right);
        }
        cell+=step;if((int32_t)(row+1u)>(int32_t)bottom)break;
    }
    (*c->currentTile)=saved;
}

uint32_t MapAdjustMoistureNeighbors(MapSurfaceContext *c,uint32_t cell)
{
    static const uint32_t delta[8]={0xffffff1c,0xffffff1d,1,229,228,227,0xffffffff,0xffffff1b};
    uint32_t n=cell-228u,flags,level,i,value;
    flags=(uint8_t)c->map->terrain[n];
    if((flags&TerrainFlagWater)&&((uint8_t)c->map->terrain[(cell)+228u]&TerrainFlagWater)){c->fertility[cell]=100;return 0;}
    if(((uint8_t)c->map->terrain[(cell)-1u]&TerrainFlagWater)&&((uint8_t)c->map->terrain[(cell)+1u]&TerrainFlagWater)){c->fertility[cell]=100;return 0;}
    if(MapMoistureFloodObjectsAround(c->floodTiles,(int32_t)cell)){c->fertility[cell]=100;return 0;}
    level=c->fertility[cell];
    if(level>90u||level<=40u){if(level==100u)c->fertility[cell]=100;return 0;}
    for(i=0;i<4u;++i){
        n=cell+delta[i];
        if((uint8_t)MapOppositePairHasMask(c->map->terrain,(int32_t)n,TerrainFlagWater)||MapMoistureFloodObjectsAround(c->floodTiles,(int32_t)n))value=100;
        else value=c->fertility[n];
        value=BoundedGrowth(c,n,value);c->adjacent[i]=value==100u;
    }
    for(i=4;i<7u;++i){
        n=cell+delta[i];value=MapMoistureOrWet(c->map->terrain,c->floodTiles,c->fertility,(int32_t)n);value=BoundedGrowth(c,n,value);c->adjacent[i]=value==100u;
    }
    value=MapMoistureNeighbourShade(c->map->terrain,c->floodTiles,c->fertility,(int32_t)cell,-229);(c->adjacent[7])=value==100u;
    return (uint32_t)MapAdjacentFlagsCount(c->adjacent);
}

void MapRevalidateWaterImages(MapSurfaceContext *c)
{
    uint32_t right,bottom;
    if(!(*c->waterRevalidationPending))return;
    MapNormalizeFloodplainAll(c);
    bottom=(c->map->height)-1u;right=(c->map->width)-1u;
    MapRebuildFertility(c,0,0,(int32_t)right,(int32_t)bottom);
    bottom=(c->map->height)-1u;right=(c->map->width)-1u;
    MapUpdateDeepwater(c,0,0,(int32_t)right,(int32_t)bottom);
    (*c->waterRevalidationPending)=0;
}
