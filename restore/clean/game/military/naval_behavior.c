#include "pharaoh/military/naval_behavior.h"

static PharaohNavalWalker *walker(PharaohNavalContext *c, int32_t id)
{ return id > 0 && (size_t)id < c->walker_count ? &c->walkers[id] : 0; }

static int32_t clamp_turn(int32_t value, int32_t last)
{ if (value >= last) return last; return value < 0 ? 0 : value; }

static int32_t split_soldiers(int32_t count, int32_t size, int32_t out[4])
{
    if (count <= 0) return 0;
    if (count <= size) { out[0] = count; return 1; }
    if (count <= 2 * size) { out[1] = count / 2; out[0] = count - out[1]; return 2; }
    out[1] = out[2] = count / 3; out[0] = count - 2 * out[1]; return 3;
}

/* Complete typed C translation of Pharaoh.exe 0x004AD4C0. */
void pharaoh_enemy_transport_unload(PharaohNavalContext *c, int32_t id, int32_t x, int32_t y)
{
    PharaohNavalWalker *s = walker(c, id); int32_t types[3], pct[3], sizes[3][4] = {{0}};
    int32_t formations[3], group, created = 0, layout = c->rules->layout_double_line;
    if (!s) return;
    if (++c->invasion_last_id > c->rules->last_invasion_id_max) c->invasion_last_id = 1;
    group = s->invasion_nation == c->rules->nation_egyptian ? 0 :
        (s->invasion_nation == c->rules->nation_bedouin ? 1 : 2);
    for (int32_t i = 0; i < 3; ++i) types[i] = c->rules->nation_types[group][i];
    pct[0] = c->invasion_percentage(c->user_data, types[0]);
    pct[1] = group == 1 ? 0 : c->invasion_percentage(c->user_data, types[1]);
    pct[2] = group == 1 ? 0 : c->invasion_percentage(c->user_data, types[2]);
    if (group == 1) layout = c->rules->layout_mob;
    (void)c->percentage_count(c->user_data, s->invasion_soldiers, pct[0]);
    int32_t count1 = c->percentage_count(c->user_data, s->invasion_soldiers, pct[1]);
    int32_t count2 = c->percentage_count(c->user_data, s->invasion_soldiers, pct[2]);
    formations[0] = split_soldiers(s->invasion_soldiers - count1 - count2, c->rules->formation_size, sizes[0]);
    formations[1] = split_soldiers(count1, c->rules->formation_size, sizes[1]);
    formations[2] = split_soldiers(count2, c->rules->formation_size, sizes[2]);
    for (group = 0; group < 3; ++group) for (int32_t k = 0; k < formations[group]; ++k) {
        int32_t fid = c->create_formation(c->user_data, types[group], layout, x, y,
            s->invasion_formation_param, s->invasion_nation, s->invasion_event_id, c->invasion_last_id);
        if (fid <= 0) continue;
        int32_t i; for (i = 0; i < sizes[group][k]; ++i)
            c->create_soldier(c->user_data, types[group], x, y, fid,
                (i + 1 + created * c->rules->wait_slots) * c->rules->wait_step);
        ++created; s->wait_ticks = (i + 1 + created * c->rules->wait_slots) * c->rules->wait_step;
    }
    s->troops_on_board = 0; s->action_state = c->rules->transport_waiting;
}

/* Complete typed C translation of Pharaoh.exe 0x004ADB40. */
void pharaoh_enemy_transport_go_to_landing(PharaohNavalContext *c, int32_t id, int32_t *moving)
{
    PharaohNavalWalker *s = walker(c,id); uint32_t terrain; int32_t x,y;
    if (!s) return; c->move_ticks(c->user_data,id,c->walker_speed(c->user_data,s->type));
    if (s->direction == c->rules->direction_destination) {
        *moving=0; x=s->landing_x; y=s->landing_y; c->nearest_free_land(c->user_data,&x,&y);
        terrain=c->terrain_at(c->user_data,x,y);
        if (terrain & (c->rules->terrain_tree|c->rules->terrain_rock|c->rules->terrain_elevation))
            { s->wait_ticks=c->rules->landing_wait; s->troops_on_board=0; s->action_state=c->rules->transport_waiting; }
        if (terrain & c->rules->terrain_water) {
            if (!(terrain & c->rules->terrain_road)) { s->wait_ticks=c->rules->landing_wait; s->troops_on_board=0; s->action_state=c->rules->transport_waiting; }
        } else if (terrain & (c->rules->terrain_building|c->rules->terrain_canal|c->rules->terrain_wall|c->rules->terrain_gatehouse))
            c->destroy_building(c->user_data,x,y);
        pharaoh_enemy_transport_unload(c,id,x,y); c->landing_message(c->user_data,s->invasion_event_id,s->grid_offset);
    } else if (s->direction == c->rules->direction_reroute) c->remove_route(c->user_data,id);
    else if (s->direction == c->rules->direction_lost) s->action_state=c->rules->corpse;
}

/* Complete typed C translation of Pharaoh.exe 0x004ADC80. */
void pharaoh_enemy_transport_go_away(PharaohNavalContext *c, int32_t id)
{
    PharaohNavalWalker *s=walker(c,id); if(!s)return;
    c->move_ticks(c->user_data,id,c->walker_speed(c->user_data,s->type));
    if(s->direction==c->rules->direction_reroute){c->remove_route(c->user_data,id);return;}
    if(s->direction!=c->rules->direction_lost){
        if(s->direction!=c->rules->direction_destination)return;
        if(s->x==c->river_entry_x&&s->y==c->river_entry_y){s->destination_x=c->river_exit_x;s->destination_y=c->river_exit_y;s->action_state=c->rules->transport_leaving;c->remove_route(c->user_data,id);return;}
        if(s->x!=c->river_exit_x||s->y!=c->river_exit_y){s->destination_x=c->river_entry_x;s->destination_y=c->river_entry_y;s->action_state=c->rules->transport_leaving;c->remove_route(c->user_data,id);return;}
        if(s->troops_on_board){c->remove_route(c->user_data,id);s->action_state=c->rules->transport_waiting;return;}
    }
    s->action_state=c->rules->corpse;
}

/* Complete typed C translation of Pharaoh.exe 0x004ADD90. */
void pharaoh_enemy_transport_evade(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id); if(!s)return;
    if(s->secondary_action==c->rules->mode_follow){c->transport_move(c->user_data,id,moving);if(s->direction==c->rules->direction_destination){s->secondary_action=c->rules->mode_waiting;*moving=0;}return;}
    if(s->secondary_action!=c->rules->mode_waiting)return; *moving=0;
    if(++s->wait_ticks<c->rules->evade_ticks)return; s->wait_ticks=0;
    int32_t enemy=c->find_closest(c->user_data,id,c->rules->evade_range,1); if(!enemy)return;
    PharaohNavalWalker *e=walker(c,enemy); int32_t d=c->general_direction(c->user_data,e->x,e->y,s->x,s->y);
    if(d>c->rules->direction_left)d=c->rules->direction_top_left;
    c->pick_escape(c->user_data,id,d,&s->destination_x,&s->destination_y); c->remove_route(c->user_data,id); s->secondary_action=c->rules->mode_follow;
}

static void transport_action(PharaohNavalContext *c,int32_t egyptian)
{
    int32_t moving=1,id=c->current_id; PharaohNavalWalker *s=walker(c,id); if(!s)return;
    if(egyptian){int32_t health=c->start_egyptian(c->user_data,id);if(health<=c->rules->damaged_percent&&health>0){s->action_state=c->rules->transport_evading;s->secondary_action=c->rules->mode_waiting;s->wait_ticks=c->rules->egyptian_transport_evade_wait;}}
    else c->start_enemy(c->user_data,id,c->rules->transport_evading);
    c->reroute_tick(c->user_data,id);
    if(s->action_state==c->rules->corpse)c->sink(c->user_data,id);
    else if(s->action_state==c->rules->transport_waiting)c->transport_wait(c->user_data,id,&moving);
    else if(s->action_state==c->rules->transport_moving)c->transport_move(c->user_data,id,&moving);
    else if(s->action_state==c->rules->transport_evading)pharaoh_enemy_transport_evade(c,id,&moving);
    else if(s->action_state==c->rules->transport_landing)pharaoh_enemy_transport_go_to_landing(c,id,&moving);
    else if(s->action_state==c->rules->transport_leaving)pharaoh_enemy_transport_go_away(c,id);
    else if(s->action_state!=c->rules->transport_idle)s->action_state=c->rules->transport_leaving;
    if(egyptian)c->set_egyptian_image(c->user_data,id,moving);else c->set_enemy_image(c->user_data,id,moving);
}

/* Complete typed dispatch translation of Pharaoh.exe 0x004ADF60. */
void pharaoh_enemy_transport_action(PharaohNavalContext *c){transport_action(c,0);}
/* Complete typed dispatch translation of Pharaoh.exe 0x004AFC40. */
void pharaoh_egyptian_transport_action(PharaohNavalContext *c){transport_action(c,1);}

/* Complete typed C translation of Pharaoh.exe 0x004AE2C0. */
void pharaoh_enemy_warship_ram(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id); if(!s)return; c->move_ship(c->user_data,id,c->rules->move_cautious);*moving=1;
    if(s->ram_cooldown){int32_t cooldown=s->ram_cooldown-1;if(cooldown<0)cooldown=0;else if(cooldown>=c->rules->ram_cooldown)cooldown=c->rules->ram_cooldown;s->ram_cooldown=cooldown;}
    else {int32_t tid=c->find_ram_target(c->user_data,id); PharaohNavalWalker *t=walker(c,tid); if(t){
        int32_t target_direction=t->direction>c->rules->direction_top_left?t->previous_direction:t->direction;
        int32_t div=c->ram_divisor(c->user_data,target_direction,s->direction);int32_t damage=s->straight_run_tiles<c->fast_run_limit(c->user_data,s->type)?s->ram_damage_fast:s->ram_damage_slow;
        int32_t reduce=t->type==c->rules->warship_type&&t->action_state==c->rules->warship_docked?c->rules->docked_target_reduction:0;
        damage=(damage-reduce)/div;c->play_ram_sound(c->user_data,div);t->hit_points-=damage;c->remove_route(c->user_data,id);
        int32_t turn=(c->random_value&2)-1;s->direction=clamp_turn(s->direction+turn,c->rules->direction_top_left);t->direction=clamp_turn(t->direction-turn,c->rules->direction_top_left);
        s->ram_cooldown=c->rules->ram_cooldown;s->action_state=c->rules->warship_attacking;s->target_id=0;c->explosion(c->user_data,t->x,t->y);}}
    if(s->direction==c->rules->direction_destination){s->action_state=c->rules->warship_attacking;s->secondary_action=c->rules->mode_waiting;}
    else if(s->direction==c->rules->direction_reroute)c->remove_route(c->user_data,id);
    else if(s->direction==c->rules->direction_lost){s->action_state=c->rules->corpse;c->remove_route(c->user_data,id);}
}

/* Complete typed C translation of Pharaoh.exe 0x004AE490. */
void pharaoh_enemy_warship_evade(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id);if(!s)return;
    if(s->secondary_action==c->rules->mode_sailing){c->warship_move(c->user_data,id,moving);if(s->direction==c->rules->direction_destination)s->secondary_action=c->rules->mode_waiting;return;}
    if(s->secondary_action!=c->rules->mode_waiting||++s->wait_ticks<c->rules->evade_ticks)return;s->wait_ticks=0;
    int32_t enemy=c->find_closest(c->user_data,id,c->rules->evade_range,1);if(!enemy){s->action_state=c->rules->warship_patrolling;return;}
    PharaohNavalWalker *e=walker(c,enemy);int32_t d=c->general_direction(c->user_data,e->x,e->y,s->x,s->y);if(d>c->rules->direction_left)d=c->rules->direction_top_left;
    c->pick_escape(c->user_data,id,d,&s->destination_x,&s->destination_y);c->remove_route(c->user_data,id);s->secondary_action=c->rules->mode_sailing;
}

/* Complete typed C translation of Pharaoh.exe 0x004AEB00. */
void pharaoh_enemy_warship_patrol(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id);if(!s)return;c->move_ship(c->user_data,id,c->rules->move_straight);*moving=1;
    if((c->random_value%c->rules->patrol_random_ticks)+c->rules->patrol_base_ticks<=++s->wait_ticks){s->wait_ticks=0;s->action_state=c->rules->warship_attacking;s->secondary_action=c->rules->mode_waiting;}
    if(s->direction==c->rules->direction_reroute||s->direction==c->rules->direction_lost){c->remove_route(c->user_data,id);return;}if(s->direction!=c->rules->direction_destination)return;
    int32_t x=-1,y=-1;for(int i=0;i<3;++i)if(c->landing_x[i]!=-1&&c->landing_y[i]!=-1){x=c->landing_x[i];y=c->landing_y[i];c->water_find_free_tile(c->user_data,&x,&y);break;}
    if(s->x==c->river_entry_x&&s->y==c->river_entry_y){s->destination_x=x<0?c->river_exit_x:x;s->destination_y=y<0?c->river_exit_y:y;}
    else if(x<0||s->x!=x||s->y!=y){s->destination_x=c->river_entry_x;s->destination_y=c->river_entry_y;}
    else{s->destination_x=c->river_exit_x;s->destination_y=c->river_exit_y;}
    s->action_state=c->rules->warship_patrolling;c->remove_route(c->user_data,id);
}

static void enemy_warship_action(PharaohNavalContext *c,int32_t egyptian)
{
    int32_t moving=0,id=c->current_id;PharaohNavalWalker *s=walker(c,id);if(!s)return;
    if(egyptian){int h=c->start_egyptian(c->user_data,id);if(h<=c->rules->damaged_percent&&h>0){s->action_state=c->rules->warship_evading;s->secondary_action=c->rules->mode_waiting;}}
    else c->start_enemy(c->user_data,id,c->rules->warship_evading);
    if((s->leave_month+c->rules->stay_months)%c->rules->months_per_year==c->game_month){s->action_state=c->rules->warship_leaving;s->destination_x=c->river_exit_x;s->destination_y=c->river_exit_y;}
    c->reroute_tick(c->user_data,id);
    if(s->action_state==c->rules->corpse)c->sink(c->user_data,id);
    else if(s->action_state==c->rules->warship_waiting){c->warship_wait(c->user_data,id,&moving);if(!egyptian)c->warship_shoot(c->user_data,id);}
    else if(s->action_state==c->rules->warship_ramming){pharaoh_enemy_warship_ram(c,id,&moving);if(!egyptian)c->warship_shoot(c->user_data,id);}
    else if(s->action_state==c->rules->warship_attacking)c->warship_attack(c->user_data,id,&moving);
    else if(s->action_state==c->rules->warship_moving){c->warship_move(c->user_data,id,&moving);if(!egyptian)c->warship_shoot(c->user_data,id);}
    else if(s->action_state==c->rules->warship_evading){pharaoh_enemy_warship_evade(c,id,&moving);if(!egyptian)c->warship_shoot(c->user_data,id);}
    else if(s->action_state==c->rules->warship_patrolling){pharaoh_enemy_warship_patrol(c,id,&moving);if(!egyptian)c->warship_shoot(c->user_data,id);}
    else if(s->action_state==c->rules->warship_leaving)c->warship_leave(c->user_data,id,&moving);
    else s->action_state=c->rules->warship_patrolling;
    if(egyptian)c->set_egyptian_image(c->user_data,id,moving);else c->set_enemy_image(c->user_data,id,moving);
}

/* Complete typed dispatch translation of Pharaoh.exe 0x004AEE10. */
void pharaoh_enemy_warship_action(PharaohNavalContext *c){enemy_warship_action(c,0);}
/* Complete typed dispatch translation of Pharaoh.exe 0x004AF970. */
void pharaoh_egyptian_warship_action(PharaohNavalContext *c){enemy_warship_action(c,1);}

/* Complete typed C translation of Pharaoh.exe 0x004A6160. */
void pharaoh_warship_move_to_attack(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id);if(!s)return;c->move_ship(c->user_data,id,c->rules->move_cautious);
    if(s->ram_cooldown){int32_t cooldown=s->ram_cooldown-1;if(cooldown<0)cooldown=0;else if(cooldown>=c->rules->ram_cooldown)cooldown=c->rules->ram_cooldown;s->ram_cooldown=cooldown;}
    else{int32_t tid=c->find_ram_target(c->user_data,id);PharaohNavalWalker *t=walker(c,tid);if(t){int target_direction=t->direction>c->rules->direction_top_left?t->previous_direction:t->direction;int div=c->ram_divisor(c->user_data,target_direction,s->direction);int damage=s->straight_run_tiles<c->fast_run_limit(c->user_data,s->type)?s->ram_damage_fast:s->ram_damage_slow;damage/=div;c->play_ram_sound(c->user_data,div);t->hit_points-=damage;c->remove_route(c->user_data,id);int turn=(c->random_value&2)-1;s->direction=clamp_turn(s->direction+turn,c->rules->direction_top_left);t->direction=clamp_turn(t->direction-turn,c->rules->direction_top_left);s->ram_cooldown=c->rules->ram_cooldown;s->action_state=c->rules->warship_hunting;s->target_id=0;c->explosion(c->user_data,t->x,t->y);}}
    if(s->direction==c->rules->direction_destination)*moving=0;else if(s->direction==c->rules->direction_reroute||s->direction==c->rules->direction_lost)c->remove_route(c->user_data,id);
}

/* Complete typed C translation of Pharaoh.exe 0x004A6890. */
void pharaoh_warship_sail_to_destination(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id);if(!s)return;if(s->x==s->destination_x&&s->y==s->destination_y)s->direction=c->rules->direction_destination;else{c->move_ship(c->user_data,id,c->rules->move_straight);*moving=1;}
    if(s->direction==c->rules->direction_reroute||s->direction==c->rules->direction_lost){c->remove_route(c->user_data,id);return;}
    if(s->direction==c->rules->direction_destination){*moving=0;if(s->action_state!=c->rules->warship_docked&&s->action_state!=c->rules->warship_hunting&&s->action_state!=c->rules->warship_going_to_dock&&c->ship_is_docked(c->user_data,id)){s->action_state=c->rules->warship_patrolling;s->secondary_action=c->rules->mode_patrol;s->patrol_x=s->x;s->patrol_y=s->y;}}
}

/* Complete typed C translation of Pharaoh.exe 0x004A6970. */
void pharaoh_warship_evade(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id);if(!s)return;if(s->secondary_action==c->rules->mode_sailing){pharaoh_warship_sail_to_destination(c,id,moving);if(s->direction==c->rules->direction_destination){s->secondary_action=c->rules->mode_waiting;*moving=0;}return;}
    if(s->secondary_action!=c->rules->mode_waiting)return;*moving=0;if(++s->wait_ticks<c->rules->evade_ticks)return;s->wait_ticks=0;int enemy=c->find_closest(c->user_data,id,c->rules->evade_range,0);if(!enemy)return;PharaohNavalWalker *e=walker(c,enemy);int d=c->general_direction(c->user_data,e->x,e->y,s->x,s->y);if(d>c->rules->direction_left)d=c->rules->direction_top_left;c->pick_escape(c->user_data,id,d,&s->destination_x,&s->destination_y);c->remove_route(c->user_data,id);s->secondary_action=c->rules->mode_sailing;
}

/* Complete typed C translation of Pharaoh.exe 0x004A6D40. */
void pharaoh_warship_attack_ship(PharaohNavalContext *c,int32_t id,int32_t *moving)
{
    PharaohNavalWalker *s=walker(c,id);if(!s)return;PharaohNavalWalker *t=walker(c,s->target_id);
    if(!t||t->state!=c->rules->alive||t->action_state==c->rules->corpse){s->target_id=c->find_enemy(c->user_data,id,c->rules->grid_size);s->secondary_action=c->rules->mode_waiting;t=walker(c,s->target_id);}
    if(s->secondary_action==c->rules->mode_follow&&t){int dist=c->maximum_distance(c->user_data,s->x,s->y,t->x,t->y),shoot=0;if(dist<c->missile_range(c->user_data,s->type)&&++s->missile_ticks>c->missile_delay(c->user_data,s->type)){s->missile_ticks=0;shoot=s->target_id!=0;}s->attack_image_offset=shoot;c->shoot(c->user_data,id,t->x,t->y);pharaoh_warship_move_to_attack(c,id,moving);if(s->direction==c->rules->direction_destination){s->secondary_action=c->rules->mode_waiting;c->remove_route(c->user_data,id);return;}if(++s->wait_ticks>c->rules->target_check_ticks){s->wait_ticks=0;if(s->destination_x!=t->x&&s->destination_y!=t->y){s->secondary_action=c->rules->mode_waiting;c->remove_route(c->user_data,id);}}return;}
    if(s->secondary_action!=c->rules->mode_waiting)return;if(t){s->secondary_action=c->rules->mode_follow;s->direction=s->previous_direction;s->destination_x=t->x;s->destination_y=t->y;c->remove_route(c->user_data,id);return;}
    s->action_state=s->action_before_attack;s->destination_x=s->patrol_x=s->x;s->destination_y=s->patrol_y=s->y;s->secondary_action=s->action_state==c->rules->warship_patrolling?c->rules->mode_patrol:c->rules->mode_waiting;s->target_id=0;c->remove_route(c->user_data,id);
}
