#include "pharaoh/walker/follow_and_attack_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
/* 004B23C0 */
void pharaoh_walker_follow_closely_live(const PharaohFollowerLive *c,int32_t id,int32_t leader,int32_t amount,int32_t delay){
    PharaohWalkerQueryRecord *w=c->walkers+id,*l=c->walkers+leader;
    for(;;){
        if(w->x==w->source_x&&w->y==w->source_y)w->is_ghost=1;
        if(w->monument_action_120==0)break;
        if(l->monument_action_120!=0){
            if(w->monument_to_building==l->monument_to_building){
                if((int32_t)((uint32_t)(int32_t)w->monument_travel_progress+(uint32_t)delay)<l->monument_travel_progress)
                    (void)pharaoh_monument_worker_advance_travel(c->monument,id,(int16_t)amount);
                goto frame;
            }
            if(w->monument_to_building==l->monument_from_building&&
                !pharaoh_monument_worker_advance_travel(c->monument,id,(int16_t)amount))goto frame;
            goto sync;
        }
        c->debug(c->debug_text);w->monument_action_120=0;
    }
    if(l->monument_action_120){w->progress_on_tile=(int8_t)((uint8_t)w->progress_on_tile+1u);if(w->progress_on_tile<=8)goto frame;w->progress_on_tile=0;goto sync;}
    int32_t phase=(int32_t)((uint32_t)(int32_t)l->progress_on_tile-(uint32_t)delay);
    if(phase<0)phase=(int32_t)((uint32_t)phase+15u);
    w->progress_on_tile=(int8_t)phase;
    if(w->progress_on_tile==8){
        pharaoh_walker_detach_from_tile(c->chain,id);
        int16_t nx=l->x;int32_t base=*c->map_base;int16_t ox=w->x,oy=w->y;
        w->x=nx;w->y=l->y;w->grid_offset=(int32_t)((uint32_t)base+(uint32_t)(int32_t)w->x+(uint32_t)((int32_t)w->y*228));
        if(w->x!=ox||w->y!=oy){w->previous_x=ox;w->previous_y=oy;}
        pharaoh_walker_attach_to_tile(c->chain,id);
        uint32_t t=c->terrain[w->grid_offset];
        if(!(t&0x40000040u))w->is_on_road=0;
        else{w->is_on_road=1;if(t&4u){uint8_t bridge=c->bridge[w->grid_offset];w->high_layer_077=0x12;
            /* 004B27BC: 1,4=>15;2=>27;3,6=>14;5=>30. */
            switch(bridge){case 0:w->target_height=0;break;case 1:case 4:w->target_height=15;break;case 2:w->target_height=27;break;
            case 3:case 6:case 7:case 8:case 9:case 10:w->target_height=14;break;case 5:case 13:w->target_height=30;break;default:w->target_height=36;break;}
        }}
    }
    if(w->progress_on_tile==0){w->previous_direction=w->direction;w->direction=l->direction;}
    if(w->high_layer_077){--w->high_layer_077;if(w->high_layer_077){w->is_ghost=1;if(w->current_height<w->target_height)++w->current_height;if(w->current_height>w->target_height)--w->current_height;goto frame;}}
    else if(w->current_height){--w->current_height;goto frame;}
    w->is_ghost=0;goto frame;
sync:
    w->monument_action_120=l->monument_action_120;w->monument_travel_length=l->monument_travel_length;
    {int32_t p=(int32_t)((uint32_t)(int32_t)l->monument_travel_progress-(uint32_t)delay);w->monument_travel_progress=(int16_t)(p<0?0:p);}
    w->monument_from_building=l->monument_from_building;w->monument_to_building=l->monument_to_building;
    w->monument_from_position=l->monument_from_position;w->monument_to_position=l->monument_to_position;w->direction=l->direction;
    (void)pharaoh_monument_worker_advance_travel(c->monument,id,0);
frame:
    w->animation_frame=l->animation_frame;
}
static int32_t distance(int16_t a,int16_t b){int32_t d=(int32_t)a-b;return d<0?-d:d;}
static int ground_troop(uint8_t t){return t>=0x0b&&t<=0x0d;}
/* 004AE650 */
void pharaoh_enemy_warship_attack_live(const PharaohEnemyWarshipAttackLive *c,int32_t id,int32_t *moving){
    PharaohWalkerQueryRecord *w=c->walkers+id;
    if(w->transport_order_15c!=9){
        if(w->transport_order_15c!=0x10)return;
        int32_t target=c->find_target(id,228);if(!target){w->action_state=InvaderWarshipActionPatrolling;return;}
        PharaohWalkerQueryRecord *t=c->walkers+target;
        uint8_t blocked=c->water[(uint32_t)*c->map_base+(uint32_t)(int32_t)t->x+(uint32_t)((int32_t)t->y*228)]==255;
        uint8_t type=t->type;
        if((ground_troop(type)||type==WalkerTypeTransport||type==WalkerTypeWarship)&&(pharaoh_crt_random_next(c->random)&1u))w->wait_ticks_next_target=(uint8_t)((int32_t)((uint32_t)*c->month+1u)%12);
        if(ground_troop(t->type)){w->destination_x=w->x;w->destination_y=w->y;}
        else if(blocked){int32_t tx=t->x-(w->x<t->x),ty=t->y-(w->y<t->y),slot;
            if(pharaoh_walker_route_get_first_available(c->walkers,target,c->route_owners,&slot)&&c->water_route(slot,w->x,w->y,tx,ty,0)){w->destination_x=(int16_t)tx;w->destination_y=(int16_t)ty;}
            else{w->destination_x=w->x;w->destination_y=w->y;}
        }else{w->destination_x=t->x;w->destination_y=t->y;*moving=1;}
        w->transport_order_15c=9;w->direction=w->previous_direction;w->target_walker_id=(int16_t)target;
        pharaoh_walker_detach_slot_link(c->walkers,c->route_owners,id);return;
    }
    int32_t target=w->target_walker_id;PharaohWalkerQueryRecord *t=c->walkers+target;
    int32_t dx=distance(w->x,t->x),dy=distance(w->y,t->y);*c->distance_dx=dx;*c->distance_dy=dy;
    int in_range=(dx>dy?dx:dy)<c->properties[w->type].missile_range;
    uint8_t attack=0;
    if(in_range){uint8_t ticks=(uint8_t)(w->reserved_06a[1]+1u);w->reserved_06a[1]=ticks;
        if(ticks>c->properties[w->type].missile_delay){w->reserved_06a[1]=0;attack=(uint8_t)(target!=0);}}
    w->reserved_06a[0]=attack;
    if(w->reserved_06a[0]){if(w->reserved_06a[0]==1)(void)pharaoh_walker_projectile_create(c->projectiles,id,w->x,w->y,t->x,t->y,0x47);
        ++w->reserved_06a[0];if(w->reserved_06a[0]>100)w->reserved_06a[0]=0;}
    if(ground_troop(c->walkers[w->target_walker_id].type)){if(in_range)*moving=0;}else c->ram_live(id,moving);
    w->wait_ticks=(int16_t)((uint16_t)w->wait_ticks+1u);
    if(w->direction==WalkerDirectionArrived||w->wait_ticks>=50){w->wait_ticks=0;w->transport_order_15c=0x10;pharaoh_walker_detach_slot_link(c->walkers,c->route_owners,id);}
}
