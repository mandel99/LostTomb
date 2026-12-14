#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"

/* Native004746D0. Width is the native third argument even for rectangles. */
void MapRefreshSurroundingEmpty(MapSurfaceContext *c,int32_t x,int32_t y,int32_t size)
{
    MapRefreshEmptyRegion(c,(int32_t)((uint32_t)x-5u),(int32_t)((uint32_t)y-5u),
        (int32_t)((uint32_t)x+5u+(uint32_t)size),(int32_t)((uint32_t)y+5u+(uint32_t)size),1,0);
}

/* Native0047BF50: common image ID, native footprint edge metadata and
 * orientation-dependent draw anchor, followed by the real empty-land pass. */
void MapPlaceSurfaceSquare(MapSurfaceContext *c,uint16_t building,
    int32_t x,int32_t y,int32_t width,int32_t height,uint32_t image,uint32_t flags)
{
    const uint32_t mode=*c->buildingOrientation;
    uint32_t cornerX=0,cornerY=0;
    if(!mode)cornerY=(uint32_t)height-1u;
    else if(mode==2){}
    else if(mode==4)cornerX=(uint32_t)width-1u;
    else{cornerX=(uint32_t)width-1u;cornerY=(uint32_t)height-1u;}
    if(x<0 || y<0 || (int32_t)((uint32_t)x+(uint32_t)width-1u)>=c->map->width ||
        (int32_t)((uint32_t)y+(uint32_t)height-1u)>=c->map->height){
        *c->placementFailed=1;return;
    }
    const uint32_t base=(uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x;
    *c->currentTile=base;
    for(int32_t row=0;row<height;++row)for(int32_t col=0;col<width;++col){
        const MapTileAreaOffset *point=&c->footprints[row][col];
        const uint32_t tile=base+point->gridOffset;
        c->map->terrain[tile]=(c->map->terrain[tile]&TerrainMaskKeptOnClear)|flags;
        c->buildingIds[tile]=(int16_t)building;
        c->propertyFlags[tile]&=0xe0u;
        if((uint32_t)width>=2u && (uint32_t)width<=6u)
            c->propertyFlags[tile]|=(uint8_t)((uint32_t)width-1u);
        c->imageIds[tile]=image;c->edgeFlags[tile]=(uint8_t)point->reserved;
        if((uint32_t)col==cornerX && (uint32_t)row==cornerY)c->edgeFlags[tile]|=0x40u;
    }
    MapRefreshSurroundingEmpty(c,x,y,width);
}
