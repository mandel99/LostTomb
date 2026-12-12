#include "pharaoh/map/fertility_region.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/core/x87_numeric.h"
_Static_assert(offsetof(PharaohFloodTile,is_floodplain)==0x18 &&
    offsetof(PharaohFloodList,depth)==8,"native fertility layout");
/* 0x00488E90 */
void pharaoh_map_fertility_refresh_region(const PharaohFertilityRegionContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint8_t meadow)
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
            const PharaohFloodTile *f=c->flood_tiles[tile];
            int32_t value=0;
            if(f) {
                if(f->is_floodplain) value=pharaoh_x87_i32_multiply_pair(f->list->depth,c->flood_scale,c->final_scale);
            } else if(c->terrain[tile]&TerrainFlagMeadow) {
                int32_t score=pharaoh_map_ring_terrain_score_800(c->rings,c->terrain,x,y,4);
                int32_t image=pharaoh_x87_i32_multiply_pair(score,c->score_scale,&one);
                c->images[tile]=*c->image_base+(uint32_t)image;
                value=pharaoh_x87_i32_multiply_pair((int32_t)((uint32_t)image+1u),c->image_scale,c->final_scale);
            }
            c->fertility[tile]=(uint8_t)value;
            *c->cursor=++tile;
        }
        tile+=(uint32_t)*c->row_skip+skip;
        *c->cursor=tile;
    }
    if(meadow) pharaoh_map_refresh_meadow(c->surface,x0,y0,x1,y1);
    pharaoh_map_refresh_floodplain(c->surface,x0,y0,x1,y1);
    pharaoh_map_refresh_road_region(c->surface,x0,y0,x1,y1);
    pharaoh_map_refresh_water(c->surface,x0,y0,x1,y1,1);
}
void pharaoh_map_fertility_refresh_region_callback(void *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint8_t meadow)
{ pharaoh_map_fertility_refresh_region(c,x0,y0,x1,y1,meadow); }
