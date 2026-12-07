#include "pharaoh/map/terrain_target_search.h"
#include "pharaoh/map/tile_adjacency.h"
/* 0x00486810 */
uint32_t pharaoh_map_find_terrain_target_region(const PharaohTerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask,int32_t min_x,int32_t min_y,int32_t max_x,int32_t max_y)
{
    (void)reserved; /* Native does not read argument three. */
    uint8_t *available=mask==0x40000u?c->available_40000:c->available_other;
    uint8_t rejected=mask==0x40000u?0x5a:0x4b;
    if(!*available) return 0;
    int32_t count=0,selection=0;
    for(int32_t row=min_y;row<max_y;++row) {
        int32_t col=min_x;
        uint32_t tile;
        if(c->row_left[row]>col) {
            col=c->row_left[row]; tile=c->row_start[row];
        } else tile=(uint32_t)*c->origin+(uint32_t)row*228u+(uint32_t)col;
        int32_t right=c->row_right[row];
        if(max_x<=right) right=max_x;
        for(;col<right;++col,++tile) {
            uint32_t flags=c->terrain[tile];
            if(flags&0x80000u) continue;
            if(mask&flags) {
                if(mask==0x40000u && pharaoh_map_terrain_count_neighbours_with(c->terrain,mask,(int32_t)tile)!=8) continue;
                if(c->walkers[c->walker_ids[tile]].type==rejected) continue;
                if(c->native_tile_bytes[tile]==0xffu) c->candidates[count++]=(int32_t)tile;
            }
            if(count==3999) {
                selection=pharaoh_map_route_find_land_fallback(c->routing,x,y,c->candidates,count);
                if(selection) goto selected;
                count=0;
            }
        }
    }
    if(count) {
        selection=pharaoh_map_route_find_land_fallback(c->routing,x,y,c->candidates,count);
        if(selection) goto selected;
    }
    *available=0;
    return 0;
selected:;
    /* Native selection is one-based; IDIV preserves negative remainder. */
    int32_t delta=(int32_t)((uint32_t)c->candidates[selection-1]-(uint32_t)*c->origin);
    *c->result_x=delta%228;
    *c->result_y=delta/228;
    return 1;
}
/* 0x004867E0 */
uint32_t pharaoh_map_find_terrain_target(const PharaohTerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask)
{
    int32_t height=*c->map_height,width=*c->map_width;
    return pharaoh_map_find_terrain_target_region(c,x,y,reserved,mask,0,0,width,height);
}
