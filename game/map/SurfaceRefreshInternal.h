#pragma once
#include "map/SurfaceTiles.h"
#include "map/SurfaceQueries.h"
#include "runtime/PlatformMeasureSpeed.h"
static inline int32_t SurfaceRectangleFits(MapSurfaceContext *c,int32_t x,int32_t y,
    int32_t width,int32_t height,uint32_t flags,uint32_t image)
{
    const MapTileArea area={c->map,c->imageIds,c->footprints,c->currentTile};
    return MapTerrainRectangleFits(&area,x,y,width,height,flags,image);
}
static inline int32_t SurfaceRockVariant(MapSurfaceContext *c,uint32_t tile)
{
    MapRockVariantContext rock={c->adjacent,c->currentTile,c->map->terrain,
        c->buildingIds,c->buildings,c->random,*c->orientation};
    return MapRoyalTombRockVariant(&rock,tile);
}
static inline int32_t SurfaceTerrainNear(MapSurfaceContext *c,int32_t x,int32_t y,
    int32_t size,int32_t radius,uint32_t mask)
{
    MapAreaCursor cursor={c->areaX,c->areaY,c->areaOffset};
    const int32_t result=MapTerrainExistsInAreaWith(c->map,x,y,size,radius,mask,&cursor);
    return result;
}
static inline int32_t SurfaceMatch(MapSurfaceContext *c,MapImageContextRecord *records,
    int32_t count,int32_t animation,uint8_t reverse)
{
    const MapImageContext image={c->adjacent,*c->orientation,c->selection};
    return MapImageContextMatch(&image,records,count,animation,reverse);
}

static inline int32_t SurfaceGroupedMatch(MapSurfaceContext *c,
    MapImageContextRecord *records,int32_t count)
{
    const MapImageContext image={c->adjacent,*c->orientation,c->selection};
    return MapImageContextMatchGrouped(&image,records,count);
}
static inline int32_t SurfaceDeepwaterHasTwoRun(const uint32_t adjacent[8])
{
    uint32_t index=0,limit=16;int32_t run=-1;
    do{
        if(run>=8)break;
        if(adjacent[index&7u]){if(run>=0)++run;}
        else{
            if(run<0)limit=index+10u;
            else if(run==2)return 1;
            run=0;
        }
        ++index;
    }while(index<limit);
    return 0;
}
