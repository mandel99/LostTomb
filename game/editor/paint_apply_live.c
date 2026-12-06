#include "pharaoh/editor/paint_apply_live.h"
static uint8_t size_check(const PharaohPaintApplyLive *c,int32_t x,int32_t y)
{
    return c->ops->grid_size_check(c->ops->user_data,*c->origin_x+x,*c->origin_y+y,4);
}
static void save_xy(int16_t *xy,int32_t x,int32_t y)
{ xy[0]=(int16_t)x; xy[1]=(int16_t)y; }
static void paint_tile(const PharaohPaintApplyLive *c,int32_t tool,int32_t x,int32_t y)
{
    const PharaohPaintOperations *o=c->ops; void *u=o->user_data;
    switch (tool) {
    case 0x74:o->clear_tile(u,x,y);break;
    case 0x75:o->set_trees(u,x,y);break;
    case 0x76:o->set_water(u,x,y);break;
    case 0xa3:o->set_rock(u,x,y,2);break;
    case 0xdf:o->set_rock(u,x,y,0x20000002);break;
    case 0xa4:o->set_rock(u,x,y,0x100002);break;
    case 0xa5:o->set_rock(u,x,y,0x200002);break;
    case 0xa6:o->set_rock(u,x,y,0x300002);break;
    case 0xc6:o->set_dune(u,x,y);break;
    case 0x7a:o->set_meadow(u,x,y);break;
    case 0xc5:o->set_marsh(u,x,y);break;
    case 0x86:o->set_floodplain(u,x,y);break;
    case 0x87:o->set_canal(u,x,y);break;
    case 0x7d:o->set_road(u,x,y);break;
    case 0x7b:pharaoh_editor_elevation_raise_tile(c->refresh,x,y);break;
    case 0x7c:pharaoh_editor_elevation_lower_tile(c->refresh,x,y);break;
    /* 0x78 and 0x81 call the verified empty 0051F780. */
    default:break;
    }
}
static void refresh_tiles(const PharaohPaintApplyLive *c,int32_t tool,int32_t x,int32_t y,int32_t r)
{
    PharaohEditorTerrainContext *p=c->refresh;
    const int32_t x0=x-r,y0=y-r,x1=x+r,y1=y+r;
    switch(tool) {
    case 0x74:pharaoh_editor_refresh_clear(p,x0,y0,x1,y1);break;
    case 0x75:pharaoh_editor_refresh_trees(p,x0,y0,x1,y1);break;
    case 0x76:pharaoh_editor_refresh_water(p,x0,y0,x1,y1);break;
    case 0x78:pharaoh_editor_refresh_shrub(p,x0,y0,x1,y1);break;
    case 0xa3:case 0xa4:case 0xa5:case 0xa6:case 0xdf:
        pharaoh_editor_refresh_rock_kind(p,x0,y0,x1,y1);break;
    case 0xc6:pharaoh_editor_refresh_dune(p,x0,y0,x1,y1);break;
    case 0xc5:pharaoh_editor_refresh_marsh(p,x0,y0,x1,y1);break;
    case 0x7a:
        c->ops->refresh_fertility(c->ops->user_data,x0-1,y0-1,x1+1,y1+1,1);
        pharaoh_editor_refresh_meadow(p,x0-4,y0-4,x1+4,y1+4);break;
    case 0x86:pharaoh_editor_refresh_floodplain(p,x0,y0,x1,y1);break;
    case 0x87:pharaoh_editor_refresh_canal(p,x0,y0,x1,y1);break;
    case 0x7d:pharaoh_editor_refresh_road(p,x0,y0,x1,y1);break;
    case 0x7b:case 0x7c:case 0x81:pharaoh_editor_refresh_elevation(p,x0,y0,x1,y1);break;
    default:break;
    }
}
/* 0x00478440 */
void pharaoh_editor_paint_apply_live(const PharaohPaintApplyLive *c,int32_t x,int32_t y)
{
    const PharaohPaintOperations *o=c->ops; void *u=o->user_data;
    *c->selected_tile=*c->grid_origin+y*228+x;
    uint32_t masked=c->terrain[*c->selected_tile]&0xeefed73fu;
    int32_t tool=*c->tool,idx;
    switch(tool) {
    case 0x77:
        if (!masked) { c->entry_xy[1]=(int16_t)y;c->entry_xy[0]=(int16_t)x; } return;
    case 0x7f:case 0x80:
        if (!masked && size_check(c,x,y)) {
            int16_t *p=tool==0x7f?c->exit_xy:c->second_exit_xy;
            p[1]=(int16_t)y;p[0]=(int16_t)x;
        } return;
    case 0x7e:
        if ((*c->invasion_index<=8?masked==0:(masked&4)!=0) && size_check(c,x,y)) {
            idx=*c->invasion_index;c->invasion_x[idx]=(int16_t)x;c->invasion_y[idx]=(int16_t)y;
        } return;
    case 0x84:
        if (masked&4) { idx=*c->fishing_index;c->fishing_x[idx]=(int16_t)x;c->fishing_y[idx]=(int16_t)y; } return;
    case 0x85:case 0x8b:
        if ((uint8_t)o->terrain_allowed(u,c->terrain[*c->herd_tile],(int8_t)(tool==0x8b))) {
            idx=*c->herd_index;
            if(tool==0x85){c->herd_x[idx]=(int16_t)x;c->herd_y[idx]=(int16_t)y;}
            else {c->wide_herd_x[idx]=x;c->wide_herd_y[idx]=y;}
        } return;
    case 0xd6:
        if ((masked&4) && o->water_edge(u,x,y)) {
            idx=*c->landing_index;c->landing_x[idx]=x;c->landing_y[idx]=y;
        } return;
    case 0x82:case 0x83:
        if (size_check(c,x,y) && o->water_corner(u,*c->selected_tile)) {
            if (tool==0x82) {
                save_xy(c->river_entry_xy,x,y);o->set_river_entry(u,(int16_t)x,(int16_t)y,1);
            } else {c->river_exit_xy[1]=(int16_t)y;c->river_exit_xy[0]=(int16_t)x;}
        } return;
    default:break;
    }
    int32_t brush=*c->brush_size;
    int32_t n=brush==0?1:brush==1?5:brush==2?13:brush==3?25:41;
    if (*c->tool_kind==10 || tool==0x81) n=1;
    uint8_t changed=0;
    for (int32_t i=0;i<n;++i) {
        const int32_t px=x+c->offsets[i].x,py=y+c->offsets[i].y;
        if (px<0 || px>=*c->width || py<0 || py>=*c->height) continue;
        int32_t tile=*c->grid_origin+228*py+px;
        int32_t building=c->building_ids[tile];
        if (building) {
            o->clear_building_tiles(u,building,px,py);
            o->delete_building(u,building);
            tool=*c->tool;
        }
        uint32_t old=c->terrain[tile];
        paint_tile(c,tool,px,py);
        uint32_t next=c->terrain[tile];
        if(next&0x10000) changed|=o->extend_floodplain(u,px,py);
        else if(next&0x22341a33) changed|=o->remove_blocked(u,px,py);
        else if(!(next&4)) changed|=o->trim_spurs(u,px,py);
        /* Water branch calls 00477F60, which returns AL=0. */
        if ((old^c->terrain[tile])&0x50004) changed|=1;
        tool=*c->tool;brush=*c->brush_size;
    }
    if (changed) {
        if (!*c->immediate_revalidation) *c->pending_revalidation=1;
        else {
            int32_t r=*c->difficulty==0?47:*c->difficulty==2?9:17;
            o->rebuild_fertility(u,x-r,y-r,x+r,y+r);
            o->refresh_region(u,x,y,r);
        }
        return;
    }
    int32_t r=brush==0?2:brush==1?3:brush==2?4:brush==3?5:6;
    if (*c->tool_kind==10) r=1;
    refresh_tiles(c,tool,x,y,r);
}
