#include "pharaoh/walker/update_cycle_live.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>
#include <string.h>
#include "pharaoh/walker/walker_state_ids.h"
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184,"walker stride");
_Static_assert(offsetof(PharaohWalkerQueryRecord,target_id_084)==0x84,"target offset");
_Static_assert(offsetof(PharaohWalkerQueryRecord,target_walker_id)==0x82,"reciprocal target offset");
_Static_assert(offsetof(PharaohWalkerQueryRecord,progress_on_tile)==0x39,"progress offset");
/* 0x00489B70 */
void pharaoh_walker_update_cycle_live(const PharaohWalkerUpdateCycleLive *c)
{
    PharaohScenarioPlayerRuntime *p=(PharaohScenarioPlayerRuntime *)(void *)c->players+*c->current_player;
    p->enemy_presence_ticks=0; p->rioters=0; p->attacking_natives=0;
    p->animal_count=0; p->kingdom_soldiers_present=0; p->soldiers=0; p->unused_walker_cycle_count=0;
    const int32_t counter=p->law_breach;
    *c->active_count=0;
    if (counter>0) p->law_breach=counter-1;
    *c->current_walker=1;
    do {
        int32_t id=*c->current_walker;
        PharaohWalkerQueryRecord *w=&c->walkers[id];
        if (w->state) {
            const int16_t target=w->target_id_084;
            if (target) {
                if (c->walkers[target].state!=WalkerStateAlive) w->target_id_084=0;
                if (c->walkers[target].target_walker_id!=id) w->target_id_084=0;
            }
            ++*c->active_count;
            pharaoh_walker_action_profile_begin(c->profile,w->type);
            c->actions[c->walkers[*c->current_walker].type](c->user);
            pharaoh_walker_action_profile_end(c->profile);
            if (c->walkers[*c->current_walker].state==WalkerStateDead) pharaoh_walker_delete(c->lifecycle,*c->current_walker);
        }
        *c->current_walker=(int32_t)((uint32_t)*c->current_walker+1u);
    } while (*c->current_walker<2000);
}
/* 0x004B27E0 */
void pharaoh_walker_route_ticks_live(const PharaohWalkerRouteTickLive *c,int32_t id,int32_t ticks)
{
    if (ticks<=0) { *c->movement_scratch=0; return; }
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    while (ticks>0) {
        --ticks;
        w->progress_on_tile=(int8_t)((uint8_t)w->progress_on_tile+1u);
        if (w->progress_on_tile>=15) {
            c->prepare(c->user,id,0);
            w->progress_on_tile=15;
            if (w->slot_link_id<=0) c->route_start(c->user,id);
            c->route_step(c->user,id);
            c->route_direction(c->user,id);
            if ((int8_t)w->direction>=8) break;
            w->route_progress=(int16_t)((uint16_t)w->route_progress+1u);
            w->previous_direction=w->direction;
            w->progress_on_tile=0;
        }
        if (w->progress_on_tile==8) pharaoh_walker_move_to_next_tile(c->motion,id);
        pharaoh_walker_movement_advance_tick(c->movement,id);
    }
    *c->movement_scratch=0;
}
