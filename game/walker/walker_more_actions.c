#include "pharaoh/walker/walker_more_actions.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/map/terrain_queries.h"
#define ADD(a,b) ((int32_t)((uint32_t)(a)+(uint32_t)(b)))
/* 0x004B21D0 */
void pharaoh_walker_choose_road_turn(const PharaohWalkerRoadTurnContext *c,int32_t id)
{
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    int32_t cell=ADD(ADD(w->x,w->y*228),*c->grid_base);
    int32_t initial=pharaoh_map_general_direction(w->x,w->y,w->destination_x,w->destination_y)&255;
    if(initial>=8) initial=0;
    int32_t forward=0,backward=4,steps_forward=0,steps_backward=0;
    int32_t d=initial;
    for(;steps_forward<8;steps_forward++,d=(d+1)&7) {
        if(!(d&1)&&(c->terrain[ADD(cell,c->directions[d])]&0x40)) { forward=d; break; }
    }
    d=initial;
    for(;steps_backward<8;steps_backward++,d=(d+7)&7) {
        if(!(d&1)&&(c->terrain[ADD(cell,c->directions[d])]&0x40)) { backward=d; break; }
    }
    w->direction=(uint8_t)(steps_forward<=steps_backward?forward:backward);
    w->reserved_046[2]=(uint8_t)(steps_forward<=steps_backward?2:0xfe); /* 0x48 */
    w->reserved_046[3]=5; /* 0x49 */
}
/* 0x0048E5E0 */
int32_t pharaoh_walker_dispatch_to_fire(const PharaohWalkerFireDispatchContext *c,int32_t id)
{
    if(*c->burning_count<=0) return 0;
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    switch(w->action_state) { case WalkerActionDying:case WalkerActionFighting:case 8:case 9:case 12:case 13:case 14:case 15: return 0; default:break; }
    w->reserved_06b=(uint8_t)(w->reserved_06b+1u);
    if(w->reserved_06b<20) return 0;
    int32_t target=pharaoh_building_maintenance_get_closest_burning_ruin(c->buildings,c->burning_ids,*c->burning_list_count,w->x,w->y,c->search);
    if(target<=0||*c->dispatch_count>25) return 0;
    PharaohBuildingTypeRecord *b=&c->buildings[target];
    w->reserved_06b=0;
    w->action_state=FiremanActionGoingToFire;
    w->destination_x=b->road_access_x;
    w->destination_y=b->road_access_y;
    w->entertainment_building_id=(int16_t)target;
    pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,id);
    b->walker_id4=(int16_t)id;
    return 1;
}
/* 0x004BBC10 */
void pharaoh_flood_spawn_walkers(const PharaohFloodWalkerSpawnContext *c)
{
    if(*c->suppressed) return;
    for(int32_t i=0;i<8;i++) {
        int32_t x=c->spawn_x[i];
        if(x<=0) continue;
        int32_t index=*c->pool_index;
        c->pool[index]=*c->random1_7;
        index=ADD(index,1);
        *c->pool_index=index;
        if(index>=100) *c->pool_index=0;
        uint32_t a=*c->iv1,b=*c->iv2;
        for(int32_t j=0;j<31;j++) {
            a=(a>>1)|(((a^(a>>4))&1u)<<30);
            b=(b>>1)|(((b^(b>>4))&1u)<<30);
        }
        *c->iv1=a; *c->iv2=b;
        *c->random1_15=a&0x7fff; *c->random1_7=a&0x7f; *c->random1_3=a&7;
        *c->random2_3=b&7; *c->random2_15=b&0x7fff; *c->random2_7=b&0x7f;
        int32_t id=pharaoh_walker_create(c->create,1,WalkerTypeFish,x,c->spawn_y[i],0);
        uint32_t random=pharaoh_crt_random_next(c->crt_random);
        c->walkers[id].animation_frame=(uint8_t)(random&31);
    }
}
