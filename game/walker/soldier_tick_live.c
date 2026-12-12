#include "pharaoh/walker/soldier_tick_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/walker/walker_state_ids.h"

#define FIELD(T,F,N) _Static_assert(offsetof(T,F)==(N), #F " native offset")
_Static_assert(sizeof(PharaohSoldierTickPlayer)==0x49d8,"player stride");
FIELD(PharaohSoldierTickPlayer,soldier_ticks,0x4634);
FIELD(PharaohSoldierTickPlayer,sound_timer_a,0x467f);
FIELD(PharaohSoldierTickPlayer,sound_timer_b,0x4680);
_Static_assert(sizeof(PharaohSoldierTickProperty)==0x38,"property stride");
_Static_assert(sizeof(PharaohSoldierLayoutSpot)==8,"layout stride");
FIELD(PharaohSoldierLayoutSpot,y,4);
_Static_assert(sizeof(PharaohNativeLegionRecord)==0x90,"formation stride");
FIELD(PharaohNativeLegionRecord,movement_mode,0x2a);
FIELD(PharaohNativeLegionRecord,destination_x,0x3a);
FIELD(PharaohNativeLegionRecord,destination_y,0x3c);
FIELD(PharaohNativeLegionRecord,destination_building_id,0x3e);
FIELD(PharaohNativeLegionRecord,recent_fight,0x50);
FIELD(PharaohNativeLegionRecord,missile_fired,0x5c);
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184,"walker stride");
FIELD(PharaohWalkerQueryRecord,ship_landing_x,0x30);
FIELD(PharaohWalkerQueryRecord,ship_landing_y,0x32);
FIELD(PharaohWalkerQueryRecord,wait_ticks,0x36);
FIELD(PharaohWalkerQueryRecord,formation_id_60,0x60);
FIELD(PharaohWalkerQueryRecord,reserved_062,0x62);
FIELD(PharaohWalkerQueryRecord,is_ghost,0x65);
FIELD(PharaohWalkerQueryRecord,combat_delay,0x6a);
FIELD(PharaohWalkerQueryRecord,reserved_06b,0x6b);
FIELD(PharaohWalkerQueryRecord,target_walker_id,0x82);
FIELD(PharaohWalkerQueryRecord,target_id_084,0x84);
FIELD(PharaohWalkerQueryRecord,created_sequence,0x86);
FIELD(PharaohWalkerQueryRecord,target_walker_created_sequence,0x88);
#undef FIELD

/* x86 low word conversion, independent of signed narrowing implementation. */
static int16_t word(int32_t n) {
    uint16_t u=(uint16_t)n;
    return (int16_t)(u<=32767u ? (int32_t)u : (int32_t)u-65536);
}
static PharaohWalkerQueryRecord *current(PharaohSoldierTickContext *c) {
    return &c->walkers[*c->current_walker];
}
static void detach(PharaohSoldierTickContext *c,int32_t id) {
    pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,id);
}
static uint8_t route_direction(const PharaohWalkerQueryRecord *w) {
    return (uint8_t)pharaoh_map_general_direction(w->x,w->y,w->destination_x,w->destination_y);
}
static void formation_destination(PharaohWalkerQueryRecord *w,const PharaohNativeLegionRecord *f) {
    w->destination_x=word((int32_t)f->destination_x+w->ship_landing_x);
    w->destination_y=word((int32_t)f->destination_y+w->ship_landing_y);
}
static void ranged_tick(PharaohSoldierTickContext *c,PharaohNativeLegionRecord *f,int32_t id) {
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    switch(w->type) {
        case WalkerTypeEnemyArcher: case WalkerTypeEnemyArcher46: case WalkerTypeEnemyArcher51: case WalkerTypeEnemyArcher52: case WalkerTypeEgyptianArcher: break;
        default: return;
    }
    ++w->reserved_06b;
    if ((int32_t)w->reserved_06b > c->properties[w->type].search_interval) {
        w->reserved_06b=0;
        int32_t found=c->find_ranged_target(c->user,id,c->properties[w->type].search_radius);
        id=*c->current_walker;
        w=&c->walkers[id];
        if (found) {
            int32_t x=*c->target_x;
            w->combat_delay=1;
            int32_t y=*c->target_y;
            /* Native stores AL into the pre-call record even if current id changes. */
            uint8_t d=c->target_direction(c->user,w->x,w->y,x,y);
            id=*c->current_walker;
            w->direction=d;
        } else w->combat_delay=0;
    }
    if (!w->combat_delay) return;
    if (w->combat_delay==1) {
        (void)pharaoh_walker_projectile_create(c->projectiles,id,w->x,w->y,*c->target_x,*c->target_y,0x47);
        id=*c->current_walker;
        f->missile_fired=6;
    }
    w=&c->walkers[id];
    ++w->combat_delay;
    if (w->combat_delay>100) w->combat_delay=0;
}

/* 0x004991A0: soldier action update; native void interface. */
void pharaoh_soldier_tick_live(PharaohSoldierTickContext *c) {
    int32_t id=*c->current_walker;
    PharaohWalkerQueryRecord *w=&c->walkers[id];
    uint8_t type=w->type;
    int32_t formation_id=w->formation_id_60;
    w->terrain_usage=2;
    PharaohSoldierTickPlayer *player=&c->players[*c->current_player];
    uint32_t speed=c->properties[type].speed;
    ++player->soldier_ticks;
    PharaohNativeLegionRecord *f=&c->formations[formation_id];
    int32_t base=(int32_t)f->movement_mode*16;
    w->ship_landing_x=word(c->layout[base+w->reserved_062[0]].x);
    w->ship_landing_y=word(c->layout[base+w->reserved_062[0]].y);
    switch(w->action_state) {
    case WalkerActionFighting: pharaoh_walker_melee_tick(c->melee,id); return;
    case WalkerActionDying: pharaoh_walker_wait_tick(c->walkers,id); return;
    case EnemyActionHolding: w->wait_ticks=0; return;
    case EnemyActionRegrouping:
        pharaoh_walker_refresh_tile_ordinal(c->tile_chain,id);
        id=*c->current_walker;
        c->walkers[id].animation_frame=0;
        detach(c,id);
        id=*c->current_walker; w=&c->walkers[id];
        w->wait_ticks=word((int32_t)w->wait_ticks-1);
        if(w->wait_ticks<=0) {
            w->wait_ticks=50;
            if(w->is_ghost && !w->reserved_062[0]) {
                /* 0047D350 is XOR EAX,EAX; RET in this exact GOG binary.
                   Native arguments are unused, including all three sound paths. */
                (void)pharaoh_native_return_zero_0047d350();
                id=*c->current_walker;
            }
            w=&c->walkers[id];
            int16_t recent=f->recent_fight;
            w->is_ghost=0;
            if(recent) w->action_state=EnemyActionAttacking;
            else {
                formation_destination(w,f);
                uint8_t d=route_direction(w);
                id=*c->current_walker;
                if(d<8) c->walkers[id].action_state=EnemyActionMarching;
            }
        }
        ranged_tick(c,f,id);
        return;
    case EnemyActionRetreating:
        w->destination_x=w->source_x;
        w->destination_y=w->source_y;
        c->move(c->user,id,speed);
        w=current(c);
        if(w->direction>=8 && w->direction<=10) w->state=2;
        return;
    case EnemyActionStanding: pharaoh_walker_refresh_tile_ordinal(c->tile_chain,id); return;
    case EnemyActionMarching:
        w->wait_ticks=word((int32_t)w->wait_ticks-1);
        if(w->wait_ticks<=0) {
            w->wait_ticks=50;
            if(w->destination_x!=(int32_t)f->destination_x+w->ship_landing_x ||
               w->destination_y!=(int32_t)f->destination_y+w->ship_landing_y) {
                formation_destination(w,f);
                uint8_t d=route_direction(w);
                id=*c->current_walker; w=&c->walkers[id];
                if(d==8) {w->action_state=EnemyActionRegrouping; return;}
                w->entertainment_building_id=f->destination_building_id;
                detach(c,id);
                id=*c->current_walker;
            }
        }
        c->move(c->user,id,speed);
        w=current(c);
        if(w->direction>=8 && w->direction<=10) w->action_state=EnemyActionRegrouping;
        return;
    case EnemyActionAttacking: {
        if(!f->recent_fight) w->action_state=EnemyActionRegrouping;
        if(w->type!=WalkerTypeEnemyArcher46 && w->type!=WalkerTypeEnemy47) {
            uint8_t *timer=(w->type==WalkerTypeEnemyArcher52 || w->type==WalkerTypeEnemy48) ? &player->sound_timer_b : &player->sound_timer_a;
            --*timer;
            if(*timer==0 || *timer>=128) {
                *timer=200;
                (void)pharaoh_native_return_zero_0047d350();
                id=*c->current_walker;
            }
        }
        w=&c->walkers[id];
        int32_t target=w->target_walker_id;
        if(c->walkers[target].state!=WalkerStateAlive) {w->target_walker_id=0; target=0;}
        if(c->walkers[target].action_state==WalkerActionDying || target<=0) {
            if(c->walkers[target].action_state==WalkerActionDying) w->target_walker_id=0;
            target=pharaoh_walker_find_nearest_unassigned_soldier(c->walkers,w->x,w->y,c->best_distance,c->distance_dx,c->distance_dy);
            if(target!=0) {
                id=*c->current_walker; w=&c->walkers[id];
                PharaohWalkerQueryRecord *t=&c->walkers[target];
                w->destination_x=t->x;
                w->destination_y=t->y;
                w->target_walker_id=word(target);
                t->target_id_084=word(id);
                w->target_walker_created_sequence=t->created_sequence;
                detach(c,id);
            }
            if(target<=0) {
                w=current(c); w->action_state=EnemyActionRegrouping; w->wait_ticks=50;
                return;
            }
            id=*c->current_walker;
        }
        c->move(c->user,id,speed);
        id=*c->current_walker; w=&c->walkers[id];
        if(w->direction==WalkerDirectionReroute || w->direction==WalkerDirectionLost) {
            w->action_state=EnemyActionRegrouping; w->target_walker_id=0;
        } else if(w->direction==WalkerDirectionArrived) {
            target=w->target_walker_id;
            w->destination_x=c->walkers[target].x;
            w->destination_y=c->walkers[target].y;
            detach(c,id);
        }
        return;
    }
    case EnemyActionIdle: return;
    default: w->action_state=EnemyActionRegrouping; return;
    }
}
