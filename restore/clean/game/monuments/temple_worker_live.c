#include "pharaoh/monuments/temple_worker_live.h"
void pharaoh_pyramid_temple_worker_live(const PharaohTempleWorkerLive *c,int32_t building,int32_t walker,uint8_t next){
    const PharaohBuildingTypeRecord *b=c->buildings+building;
    PharaohWalkerQueryRecord *w=c->walkers+walker;
    uint8_t variant=b->pyramid_size_variant;
    if(!pharaoh_pyramid_has_complex_temple(*c->style,c->temple_types,variant)){w->action_state=next;return;}
    int32_t cell=(int32_t)((uint32_t)c->temple_offsets[variant]+(uint32_t)b->grid_offset-(uint32_t)*c->grid_origin);
    pharaoh_pyramid_map_segment_update(c->surface,cell%228,cell/228,3,0);
    cell=*c->target_cell;
    if(!cell||cell!=w->destination_grid_offset){w->action_state=next;return;}
    w->wait_ticks=(int16_t)((uint16_t)w->wait_ticks+1u);
    if(w->wait_ticks<200)return;
    cell=(int32_t)((uint32_t)cell-(uint32_t)*c->grid_origin);
    int32_t x=cell%228,y=cell/228;
    int32_t id=pharaoh_building_allocate(c->allocation,(uint32_t)*c->current_player,(uint32_t)*c->target_kind,x,y,0,0);
    pharaoh_building_construction_add_to_map(c->construction,(uint32_t)*c->current_player,*c->target_kind,id,x,y,2,1,0);
    pharaoh_map_refresh_channel_region(c->surface,0,0,*c->map_width-1,*c->map_height-1,0);
    b=c->buildings+id;int32_t size=b->size;
    pharaoh_map_routing_update_citizen_rect(c->routing,b->x-size,b->y-size,b->x+size,b->y+size,1);
    size=b->size;
    pharaoh_map_routing_update_land_noncitizen_rect(c->terrain,c->building_ids,c->buildings,c->noncitizen,*c->grid_origin,*c->map_width,*c->map_height,b->x-size,b->y-size,b->x+size,b->y+size);
    w->action_state=next;
    pharaoh_building_construction_add_to_map(c->construction,(uint32_t)*c->current_player,*c->target_kind,id,x,y,2,0,0);
}
