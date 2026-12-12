#include "pharaoh/walker/service_roam_live.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,reserved_046)==0x46,"roam flags");
static int32_t next_counter(int32_t n) {return (int32_t)((uint32_t)n+1u);}
static void rotate(PharaohWalkerQueryRecord *w) {
    int8_t d=(int8_t)(w->direction+w->reserved_046[2]);
    w->direction=(uint8_t)(d>6?0:d<0?6:d);
}
void pharaoh_walker_service_roam_live(const PharaohServiceRoamContext *c,int32_t id,int32_t steps) {
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    int32_t counter=0;
    if(!w->reserved_046[0]) {
        *c->movement_scratch=1;
        pharaoh_walker_speed_schedule_live(c->speed,*c->current_walker,(uint32_t)c->properties[w->type].speed);
        if(w->direction==WalkerDirectionArrived) {w->reserved_046[0]=1;w->roam_length=0;}
        else if(w->direction==WalkerDirectionReroute || w->direction==WalkerDirectionLost) w->reserved_046[0]=1;
        if(!w->reserved_046[0]) return;
        w->reserved_046[3]=100;w->direction=w->previous_direction;
    }
    /* Native EBX persists across all movement ticks, not just one intersection. */
    while(steps>0) {
        --steps;
        w->progress_on_tile=(int8_t)((uint8_t)w->progress_on_tile+1u);
        if(w->progress_on_tile>=15) {
            w->progress_on_tile=15;
            int32_t reverse=((int8_t)w->previous_direction+4)%8;
            ++w->reserved_046[1];
            if(c->prepare_eax(c->user_data,id,0)) return;
            int32_t count=(int32_t)pharaoh_walker_service_choices_live(c->choices,w->grid_offset,(uint32_t)id);
            if(count<=0) {
                PharaohWalkerQueryRecord *cur=&c->walkers[*c->current_walker];cur->roam_length=cur->max_roam_length;return;
            }
            const uint32_t *q=c->choices->choices;
            if(count==1) {
                w->direction=(uint8_t)((uint32_t)counter*2u);
                /* Original reads signed direction index; valid engine state must
                 * keep the resulting lookup inside the native backing region. */
                while(!q[(int8_t)w->direction]) {
                    int32_t old=counter;counter=next_counter(counter);
                    if(old>=4) break;
                    w->direction=(uint8_t)((uint32_t)counter*2u);
                }
            } else {
                int search=1;
                if(count==2) {
                    if(w->reserved_046[3]==255) {pharaoh_walker_choose_road_turn(c->road_turn,id);reverse=-1;}
                } else {
                    w->direction=(uint8_t)((c->tile_random[w->grid_offset]+w->reserved_046[1])&6u);
                    if(q[(int8_t)w->direction] && (int8_t)w->direction!=reverse) search=0;
                    else {
                        --w->reserved_046[3];
                        if((int8_t)w->reserved_046[3]<=0) {pharaoh_walker_choose_road_turn(c->road_turn,id);reverse=-1;}
                    }
                }
                if(search) {
                    while(!q[(int8_t)w->direction] || (int8_t)w->direction==reverse) {
                        rotate(w);int32_t old=counter;counter=next_counter(counter);if(old>=4) break;
                    }
                }
            }
            w->route_progress=(int16_t)((uint16_t)w->route_progress+1u);
            w->previous_direction=w->direction;w->progress_on_tile=0;
        }
        pharaoh_walker_movement_advance_tick(c->movement,id);
        if(w->progress_on_tile==8) pharaoh_walker_move_to_next_tile(c->motion,id);
    }
}
