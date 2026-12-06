#include "pharaoh/simulation/flood_tile_live.h"
#include "pharaoh/map/tile_adjacency.h"
#include "pharaoh/ui/city_undo_live.h"
#include <stddef.h>

_Static_assert(sizeof(PharaohFloodTilePlayer)==0x49d8, "player stride");
_Static_assert(offsetof(PharaohFloodTilePlayer,flood_farm_policy)==0x4998,"policy offset");
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108,"building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,render_tint_bf)==0xbf,"flood marker");
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184,"walker stride");
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohFloodTile,grid_offset)==8 && offsetof(PharaohFloodTile,is_floodplain)==0x18,"native tile layout");
_Static_assert(offsetof(PharaohFloodList,depth)==8,"native list depth");
#endif

/* Read coordinates anew before each native owner call. */
#define RECT(t,r) (t)->x-(r),(t)->y-(r),(t)->x+(r),(t)->y+(r)
static void refresh_routes(PharaohFloodTileLiveContext *c,const PharaohFloodTile *t)
{
    PharaohSceneRouting *r=c->routing;
    const PharaohSavedGameGeometry *g=r->geometry;
    pharaoh_map_routing_update_water_rect(r->terrain,r->tile_direction,r->water,
        g->grid_start,g->width,g->height,RECT(t,1));
    pharaoh_map_routing_update_citizen_rect(r,RECT(t,1),0);
    g=r->geometry;
    pharaoh_map_routing_update_land_noncitizen_rect(r->terrain,r->building_ids,r->buildings,
        r->noncitizen,g->grid_start,g->width,g->height,RECT(t,1));
}
static int32_t farm_origin(const PharaohFloodTileLiveContext *c,const PharaohBuildingTypeRecord *b)
{
    return *c->map_origin+b->x+228*b->y;
}
static int exempt_building(int16_t type)
{
    switch(type) {
    case 0x63: case 0x58: case 0x59: case 0x5d: case 0x51: case 0x5a: case 0x8a: return 1;
    default: return 0;
    }
}
static int stranded_type(uint8_t type)
{
    switch(type) { /* byte dispatch table at 0x004BE054 */
    case 0x14: case 0x19: case 0x4d: case 0x4e: case 0x64: case 0x65: return 1;
    default: return 0;
    }
}
static int32_t dry_direction(const uint32_t *a)
{
    int32_t best=0,best_start=-1,start=-1,len=0;
    for(int32_t i=0;i<16;++i) {
        if(a[i&7]!=0) {
            if(start<0) start=i;
            ++len;
            if(i!=15) continue;
        }
        /* Native resets the run ONLY when it establishes a new record. */
        if(len>best) { best=len; best_start=start; start=-1; len=0; }
    }
    return (best/2+best_start)&7;
}
static int16_t add16(int16_t a,int32_t b)
{
    return (int16_t)(uint16_t)((uint32_t)(uint16_t)a+(uint32_t)b);
}
static void move_stranded(PharaohFloodTileLiveContext *c,int32_t offset)
{
    /* 0x004BE0A8: direction switch, grid stride 228. */
    static const int8_t dx[8]={0,1,1,1,0,-1,-1,-1};
    static const int8_t dy[8]={-1,-1,0,1,1,1,0,-1};
    int32_t id=c->chain->grid_heads[offset];
    PharaohWalkerQueryRecord *w=c->chain->walkers;
    while(w[id].next_walker_id_on_same_tile!=id && id!=0) {
        PharaohWalkerQueryRecord *p=&w[id];
        if(stranded_type(p->type)) {
            *c->adjacent_tile=(uint32_t)offset;
            pharaoh_map_adjacent_terrain_any(c->adjacent_flags,c->terrain,offset,4);
            int32_t d=dry_direction(c->adjacent_flags);
            pharaoh_walker_detach_from_tile(c->chain,id);
            p->cross_country_x=add16(p->cross_country_x,32*dx[d]);
            p->x=add16(p->x,2*dx[d]);
            p->cross_country_y=add16(p->cross_country_y,32*dy[d]);
            p->y=add16(p->y,2*dy[d]);
            p->grid_offset=(int32_t)((uint32_t)p->grid_offset+(uint32_t)(2*(dx[d]+228*dy[d])));
            pharaoh_walker_attach_to_tile(c->chain,id);
        }
        /* Deliberately read next AFTER detach/attach, just as native does. */
        id=p->next_walker_id_on_same_tile;
    }
}
void pharaoh_flood_tile_update_live(PharaohFloodTileLiveContext *c,
    const PharaohFloodTile *t,uint8_t flooded)
{
    const int32_t offset=t->grid_offset;
    uint32_t terrain;
    int32_t id;
    if(flooded!=0) {
        terrain=c->terrain[offset];
        c->native_tile_byte[offset]=0;
        terrain=(terrain&UINT32_C(0xffffefff))|4u;
        c->terrain[offset]=terrain;
        uint8_t fertility=0;
        if(t->is_floodplain!=0)
            fertility=c->fertility_x87(c->numeric_user,t->list->depth,
                0.03333333333333333,99.0); /* 0x0056F528, 0x0056F660 */
        id=c->building_ids[offset];
        c->fertility[offset]=fertility;
        uint32_t masked=terrain&UINT32_C(0xeefed77f);
        if(masked&0x40u) c->terrain[offset]=(terrain&~UINT32_C(0x40))|UINT32_C(0x8000000);
        refresh_routes(c,t);
        pharaoh_map_refresh_floodplain(c->surface,RECT(t,1));
        pharaoh_map_refresh_water(c->surface,RECT(t,2),0);
        pharaoh_map_refresh_road_region(c->surface,RECT(t,2));
        pharaoh_map_refresh_channel_region(c->surface,RECT(t,2),0);
        if((masked&8u)!=0 && id!=0) {
            PharaohBuildingTypeRecord *b=&c->buildings[id];
            if(!exempt_building(b->building_type) && b->state!=6) {
                if((uint8_t)pharaoh_building_is_farm(c->buildings,id)==0) {
                    b->state=6; b->render_tint_bf=1;
                } else {
                    PharaohFloodTilePlayer *p=&c->players[*c->current_player];
                    if(p->flood_farm_policy!=0) { p->flood_farm_policy=2; b->state=6; }
                    else {
                        int32_t start=farm_origin(c,b);
                        int full=1;
                        for(int32_t y=0;y<3 && full;++y) {
                            for(int32_t x=0;x<3;++x) {
                                int32_t i=start+228*y+x;
                                uint32_t a=c->terrain[i];
                                if(a&8u) { c->footprint[i]=0; c->terrain[i]=a&~UINT32_C(8); }
                                else full=0; /* finish current row; stop before next */
                            }
                        }
                        b->farm_progress=0; b->num_workers=0;
                        b->runtime_value_a6=0; b->runtime_value_a7=0;
                        pharaoh_map_refresh_floodplain(c->surface,RECT(t,2));
                        pharaoh_map_refresh_water(c->surface,RECT(t,2),0);
                    }
                }
            }
        }
        int32_t walker=c->chain->grid_heads[offset];
        PharaohWalkerQueryRecord *w=c->chain->walkers;
        while(walker!=0 && w[walker].next_walker_id_on_same_tile!=walker) {
            if(w[walker].type!=0x0e && w[walker].type!=0x1c)
                pharaoh_walker_set_state_dead(w,walker);
            walker=w[walker].next_walker_id_on_same_tile;
        }
        return;
    }
    id=c->building_ids[offset];
    terrain=c->terrain[offset];
    if(terrain&4u) {
        terrain &= UINT32_C(0xfbfffffb);
        c->terrain[offset]=terrain;
        if(terrain&UINT32_C(0x8000000)) c->terrain[offset]=(terrain&~UINT32_C(0x8000000))|0x40u;
        pharaoh_map_update_channel_images(c->surface,RECT(t,3));
        refresh_routes(c,t);
        pharaoh_map_refresh_floodplain(c->surface,RECT(t,2));
        pharaoh_map_refresh_water(c->surface,RECT(t,2),0);
        pharaoh_map_refresh_road_region(c->surface,RECT(t,3));
        pharaoh_map_refresh_channel_region(c->surface,RECT(t,3),0);
        move_stranded(c,offset);
    } else {
        pharaoh_map_refresh_floodplain(c->surface,t->x,t->y,t->x+1,t->y+1);
        pharaoh_map_refresh_water(c->surface,RECT(t,1),0);
        pharaoh_map_refresh_road_region(c->surface,RECT(t,2));
        pharaoh_map_refresh_channel_region(c->surface,RECT(t,2),0);
    }
    if((uint8_t)pharaoh_building_is_farm(c->buildings,id)!=0 &&
       (uint8_t)pharaoh_building_region_has_terrain_4(c->occupancy,id)==0) {
        int32_t start=farm_origin(c,&c->buildings[id]);
        for(int32_t y=0;y<3;++y) {
            int32_t i=start+y*228;
            c->footprint[i]=2; c->footprint[i+1]=2; c->footprint[i+2]=2;
            for(int32_t x=0;x<3;++x) c->terrain[i+x]|=8u;
        }
        pharaoh_city_undo_place_farm(c->farm_draw,id,0);
    }
}
#undef RECT
