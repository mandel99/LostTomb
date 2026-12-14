#include "map/FertilityRegion.h"
#include "map/TerrainFlags.h"
#include "core/X87Numeric.h"
_Static_assert(offsetof(FloodTile,isFloodplain)==0x18 &&
    offsetof(FloodList,depth)==8,"native fertility layout");
/* 0x00488E90 */
void MapFertilityRefreshRegion(const FertilityRegionContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint8_t meadow)
{
    static const double one=1.0;
    if(x0<0) x0=0;
    if(y0<0) y0=0;
    int32_t width=*c->width;
    if(x1>=width) x1=(int32_t)((uint32_t)width-1u);
    int32_t height=*c->height;
    if(y1>=height) y1=(int32_t)((uint32_t)height-1u);
    uint32_t skip=(uint32_t)width-(uint32_t)x1+(uint32_t)x0-1u;
    uint32_t tile=(uint32_t)*c->origin+(uint32_t)y0*228u+(uint32_t)x0;
    *c->cursor=tile;
    for(int32_t y=y0;y<=y1;y=(int32_t)((uint32_t)y+1u)) {
        for(int32_t x=x0;x<=x1;x=(int32_t)((uint32_t)x+1u)) {
            const FloodTile *f=c->floodTiles[tile];
            int32_t value=0;
            if(f) {
                if(f->isFloodplain) value=X87I32MultiplyPair(f->list->depth,c->floodScale,c->finalScale);
            } else if(c->terrain[tile]&TerrainFlagMeadow) {
                int32_t score=MapRingTerrainScore800(c->rings,c->terrain,x,y,4);
                int32_t image=X87I32MultiplyPair(score,c->scoreScale,&one);
                c->images[tile]=*c->imageBase+(uint32_t)image;
                value=X87I32MultiplyPair((int32_t)((uint32_t)image+1u),c->imageScale,c->finalScale);
            }
            c->fertility[tile]=(uint8_t)value;
            *c->cursor=++tile;
        }
        tile+=(uint32_t)*c->rowSkip+skip;
        *c->cursor=tile;
    }
    if(meadow) MapRefreshMeadow(c->surface,x0,y0,x1,y1);
    MapRefreshFloodplain(c->surface,x0,y0,x1,y1);
    MapRefreshRoadRegion(c->surface,x0,y0,x1,y1);
    MapRefreshWater(c->surface,x0,y0,x1,y1,1);
}
void MapFertilityRefreshRegionCallback(void *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint8_t meadow)
{ MapFertilityRefreshRegion(c,x0,y0,x1,y1,meadow); }
