#include "pharaoh/monuments/construction_live.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohMonumentImagePart)==52,"part stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,sun_temple_variant)==0x54,"slot offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,royal_tomb_progress)==0x60,"progress offset");
static void position_main(PharaohMonumentConstructionLive *c,int32_t id,int32_t x,int32_t y,int32_t dx,int32_t dy){
    PharaohBuildingTypeRecord *b=&c->buildings[id];
    b->x=(int16_t)((uint32_t)x+(uint32_t)dx); b->y=(int16_t)((uint32_t)y+(uint32_t)dy);
    b->grid_offset=(int32_t)((uint32_t)*c->map_origin+228u*((uint32_t)y+(uint32_t)dy)+(uint32_t)x+(uint32_t)dx);
}
static void clear_progress(PharaohBuildingTypeRecord *b,int32_t slot,int32_t primary){
    b->sun_temple_variant=slot;b->monument_stage=0;b->royal_tomb_progress=primary;b->monument_worker_id=0;
}
void pharaoh_sun_temple_construct_live(PharaohMonumentConstructionLive *c,int32_t x,int32_t y,int32_t id){
    int32_t slot=pharaoh_construction_monument_register(c->support,id);
    position_main(c,id,x,y,c->sun_parts[0].dx,c->sun_parts[0].dy);
    PharaohBuildingTypeRecord *b=&c->buildings[id]; b->subtype=0;b->size=(uint8_t)c->sun_parts[0].size;b->runtime_value_038=0;clear_progress(b,slot,1);
    pharaoh_sun_temple_update_map(c->image,id);pharaoh_map_building_undo_capture(c->undo,id);
    for(int32_t i=1;i<=99;i++){
        const PharaohMonumentImagePart *p=&c->sun_parts[i];
        int32_t child=pharaoh_building_allocate(c->allocation,*c->player,0xd5,(int32_t)((uint32_t)x+(uint32_t)p->dx),(int32_t)((uint32_t)y+(uint32_t)p->dy),0,id+1);
        b=&c->buildings[child];b->runtime_value_038=(int16_t)id;c->buildings[id].next_part_building_id=(int16_t)child;
        b->next_part_building_id=0;b->subtype=(int16_t)i;b->size=(uint8_t)p->size;clear_progress(b,slot,0);
        pharaoh_sun_temple_update_map(c->image,child);pharaoh_map_building_undo_capture(c->undo,child);id=child;
    }
}
void pharaoh_lighthouse_construct_live(PharaohMonumentConstructionLive *c,PharaohLighthouseConstructionReceiver *r,int32_t x,int32_t y,int32_t id,uint8_t skip_register){
    int32_t slot=0;if(!skip_register)slot=pharaoh_construction_monument_register(c->support,id);
    position_main(c,id,x,y,*r->primary_dx,*r->primary_dy);
    PharaohBuildingTypeRecord *b=&c->buildings[id];b->subtype=0;b->size=(uint8_t)*r->primary_size;b->runtime_value_038=0;clear_progress(b,slot,1);
    pharaoh_map_building_undo_capture(c->undo,id);r->update_map(r->user_data,id);
    int32_t child=pharaoh_building_allocate(c->allocation,*c->player,0xe4,(int32_t)((uint32_t)x+(uint32_t)*r->secondary_dx),(int32_t)((uint32_t)y+(uint32_t)*r->secondary_dy),0,id+1);
    b=&c->buildings[child];b->runtime_value_038=(int16_t)id;c->buildings[id].next_part_building_id=(int16_t)child;b->next_part_building_id=0;
    b->subtype=(int16_t)*r->secondary_subtype;b->size=(uint8_t)*r->secondary_size;clear_progress(b,slot,0);
    pharaoh_map_building_undo_capture(c->undo,child);r->update_map(r->user_data,child);*r->state=0;pharaoh_map_refresh_all_tiles(c->surface);
}
