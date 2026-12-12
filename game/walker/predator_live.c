/* Predator walker actions. */
#include "pharaoh/walker/predator_live.h"
#include "pharaoh/walker/walker_action_ids.h"

#include "pharaoh/military/army_update.h"
#include "pharaoh/scenario/player_record.h"

#include <string.h>
#include "pharaoh/walker/walker_state_ids.h"

enum {
    MAP_WIDTH = 228,
    STATE_DEAD = 2, RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    /* crocodile, type 82: image groups 0x00F55DA4..0x00F55DC4 and 0x00F56E14 */
    CROC_WALK = 62, CROC_DEATH = 63, CROC_ATTACK = 64, CROC_SWIM = 65, CROC_SWIM_IDLE = 66,
    CROC_DEATH_WATER = 588,
    /* hyena, type 83: 0x00F561F4..0x00F56214 */
    HYENA_WALK = 200, HYENA_ATTACK = 201, HYENA_DEATH = 202, HYENA_REST = 203, HYENA_HOWL = 204,
    /* hippo, type 84: 0x00F56E6C..0x00F56EA4 */
    HIPPO_WALK = 599, HIPPO_DEATH = 600, HIPPO_RUN = 601, HIPPO_SWIM = 602, HIPPO_DIVE = 603,
    HIPPO_SWIM_IDLE = 604, HIPPO_IDLE = 605, HIPPO_SIDE_SHOW = 606,
    /* asp 102 0x00F5704C.., lion 103 0x00F57074.., scorpion 104 0x00F5709C.. */
    ASP_WALK = 659, LION_WALK = 664, LION_ATTACK = 665, LION_DEATH = 666, LION_REST = 667,
    LION_SIT = 668, SCORPION_WALK = 669
};

static PharaohWalkerQueryRecord *current(const PharaohPredatorLive *c)
{
    return &c->walkers[*c->current_walker];
}

/* 1 when the tile and its eight neighbours all carry terrain bit 4 (water). */
static int surrounded_by_water(const PharaohPredatorLive *c, int32_t tile)
{
    static const int32_t around[9] = {0, -MAP_WIDTH, 1, MAP_WIDTH, -1, 1 - MAP_WIDTH,
        -1 - MAP_WIDTH, 1 + MAP_WIDTH, MAP_WIDTH - 1};
    for (int i = 0; i < 9; i++)
        if ((c->terrain[tile + around[i]] & 4u) == 0) return 0;
    return 1;
}

static int32_t speed_for(int32_t speed, int surrounded)
{
    return surrounded ? speed >> 1 : speed;
}

static void move(const PharaohPredatorLive *c, int32_t speed)
{
    c->move(c->user_data, *c->current_walker, speed);
}

static void detach(const PharaohPredatorLive *c)
{
    c->detach_slot(c->user_data, *c->current_walker);
}

/* Head for a free spot next to formation point (+x, +y); 1 on success. */
/* `home` picks the herd formation's home tile, otherwise its destination. */
static int leave_for_spot(const PharaohPredatorLive *c, const int32_t (*offsets)[2], int16_t herd,
    int home)
{
    const PharaohArmyFormation *formation = (const PharaohArmyFormation *)(const void *)c->formations + herd;
    const int16_t x = home ? formation->home_x : formation->destination_x;
    const int16_t y = home ? formation->home_y : formation->destination_y;
    PharaohWalkerQueryRecord *w = current(c);
    int32_t spot;

    pharaoh_random_generator_advance(&c->random);
    spot = c->find_spot(c->user_data, x, y, (int32_t)(c->random.values->random_1_15_bit & 15u),
        w->x, w->y, 0);
    if (spot < 0 || spot >= 16) return 0;
    detach(c);
    w = current(c);
    w->destination_x = (int16_t)(offsets[spot][0] + x);
    w->destination_y = (int16_t)(offsets[spot][1] + y);
    w->action_state = AnimalActionMoving;
    return 1;
}

/* Copy the followed walker's tile when it moved; 1 when it was copied. */
static int follow_leader(const PharaohPredatorLive *c, int16_t leader)
{
    const PharaohWalkerQueryRecord *l;
    PharaohWalkerQueryRecord *w = current(c);
    if (leader == 0) return 0;
    l = &c->walkers[leader];
    if (l->x == w->destination_x && l->y == w->destination_y) return 0;
    detach(c);
    w = current(c);
    w->destination_x = l->x;
    w->destination_y = l->y;
    return 1;
}

static void start_wandering(PharaohWalkerQueryRecord *w)
{
    w->direction = w->previous_direction;
    w->action_state = PredatorActionWandering;
    w->wait_ticks = (int16_t)(w->animal_rest_units * 5);
}

static void crocodile_image(const PharaohPredatorLive *c, int surrounded)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t frame = w->frame_tick;
    int32_t dir = (int8_t)w->direction - *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    switch (w->action_state) {
    case WalkerActionDying:
        if (surrounded)
            w->image_id = c->image_groups[CROC_DEATH_WATER][0] +
                (w->wait_ticks >= 23 ? 22 : w->wait_ticks);
        else
            w->image_id = c->image_groups[CROC_DEATH][0] + (w->wait_ticks >= 8 ? 7 : w->wait_ticks);
        break;
    case WalkerActionFighting:
        w->image_id = c->image_groups[CROC_ATTACK][0] + frame * 8 + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2: case PredatorActionFollowing:
        w->image_id = c->image_groups[surrounded ? CROC_SWIM : CROC_WALK][0] + frame * 8 + dir;
        break;
    case PredatorActionWandering:
        w->image_id = c->image_groups[CROC_WALK][0] + frame * 8 + dir;
        break;
    case AnimalActionIdle:
        w->image_id = c->image_groups[CROC_WALK][0] + dir;
        break;
    default:
        if (surrounded) w->image_id = c->image_groups[CROC_SWIM_IDLE][0] + frame * 8 + dir;
        else w->image_id = c->image_groups[CROC_WALK][0] + dir;
        break;
    }
}

void pharaoh_walker_crocodile_action_live(const PharaohPredatorLive *c) /* 0x0049D0F0 */
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = current(c);
    int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    int16_t *animals = &((PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player)->animal_count;
    const uint16_t count = (uint16_t)((uint16_t)*animals + 1u);
    int completed = 0, surrounded;
    int16_t herd, leader;

    w->frame_tick = w->frame_tick + 1;
    surrounded = surrounded_by_water(c, w->grid_offset);
    if (surrounded) w->frames_per_image = 11;
    if (w->frame_tick >= w->frames_per_image) {
        w->frame_tick = 0;
        w->animation_frame++;
        completed = 1;
    }
    w->terrain_usage = 6;
    *animals = (int16_t)count;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    herd = w->formation_id_60;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    switch (w->action_state) {
    case WalkerActionFighting:
        c->sound(c->user_data, id, 7, 2);
        current(c)->frames_per_image = 7;
        c->melee(c->user_data, *c->current_walker);
        break;
    case WalkerActionDying:
        w->frames_per_image = 8;
        c->corpse_tick(c->user_data, id);
        break;
    case AnimalActionHidden:
        if (--w->wait_ticks <= 0) {
            w->frame_tick = 0;
            w->frames_per_image = 8;
            w->action_state = AnimalActionIdle;
        }
        w->image_id = 0;
        return;
    case AnimalActionIdle:
        c->choose_action(c->user_data, id);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2:
        move(c, speed_for(speed, surrounded));
        w = current(c);
        if (w->direction == RouteFinished) {
            detach(c);
        } else if (w->direction == RouteLost || w->direction == RouteReached) {
            w->direction = w->previous_direction;
            c->choose_action(c->user_data, *c->current_walker);
        }
        break;
    case AnimalActionResting:
        if (--w->wait_ticks <= 0 && !leave_for_spot(c, c->spot_offsets, herd, 0))
            current(c)->wait_ticks = 100;
        if (completed) c->hunt(c->user_data, *c->current_walker);
        break;
    case PredatorActionHunting:
        c->hunt(c->user_data, id);
        break;
    case PredatorActionWandering:
        if (leave_for_spot(c, c->spot_offsets, herd, 0)) break;
        if (leave_for_spot(c, c->spot_offsets, herd, 1)) break;
        current(c)->state = STATE_DEAD;
        return;
    case PredatorActionFollowing:
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0) {
            w->attack_timer = 0;
            w->action_state = PredatorActionWandering;
            break;
        }
        (void)follow_leader(c, leader);
        move(c, speed_for(speed, surrounded));
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteLost) start_wandering(w);
        else if (w->direction == RouteReached && !follow_leader(c, leader)) start_wandering(current(c));
        break;
    case PredatorActionHuntMoving:
        move(c, speed_for(speed, surrounded));
        c->hunt(c->user_data, *c->current_walker);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteLost || w->direction == RouteReached) start_wandering(w);
        break;
    case AnimalActionKilled:
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        w = current(c);
        if (++w->wait_ticks > 500) w->action_state = WalkerActionDying;
        break;
    default:
        w->action_state = AnimalActionIdle;
        break;
    }
    crocodile_image(c, surrounded);
}

/* ---- hyena 83, asp 102, lion 103, scorpion 104 ---- */

typedef struct StalkerProfile {
    int32_t melee_sound;
    int32_t melee_cycle, choose_cycle, sit_cycle, rest_cycle, wander_cycle, howl_cycle;
    int32_t move_cycle; /* 0: the move actions keep their cycle */
    int32_t chase_cycle, default_cycle;
    int frame_reset;    /* a new trip restarts the animation counter */
    int retry_random;   /* a failed trip draws the next rest time */
    int16_t fail_wait;
    uint32_t choose_mod, choose_add, arrive_mod, arrive_add;
    int lion_cycles;    /* resting 10, sitting 4 after arriving */
    void (*image)(const PharaohPredatorLive *c);
} StalkerProfile;

/* Rest (18) or sit (19), then draw the rest time. */
static void stalker_rest(const PharaohPredatorLive *c, PharaohWalkerQueryRecord *w,
    uint32_t mod, uint32_t add, int lion_cycles)
{
    pharaoh_random_generator_advance(&c->random);
    if ((c->random.values->random_1_15_bit & 1u) != 0) {
        w->action_state = AnimalActionResting;
        if (lion_cycles) w->frames_per_image = 10;
    } else {
        w->action_state = PredatorActionMovingAlt2;
        if (lion_cycles) w->frames_per_image = 4;
    }
    pharaoh_random_generator_advance(&c->random);
    w->wait_ticks = (int16_t)(c->random.values->random_1_15_bit % mod + add);
}

static void stalker_failed_trip(const PharaohPredatorLive *c, const StalkerProfile *p)
{
    PharaohWalkerQueryRecord *w = current(c);
    if (p->retry_random) {
        pharaoh_random_generator_advance(&c->random);
        w->wait_ticks = (int16_t)(c->random.values->random_1_15_bit % 100u);
    } else {
        w->wait_ticks = p->fail_wait;
    }
}

static int32_t image_direction(const PharaohPredatorLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t dir;
    if (w->frame_tick >= w->frames_per_image || w->frame_tick < 0) w->frame_tick = 0;
    dir = (int8_t)w->direction - *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    return dir;
}

static void hyena_image(const PharaohPredatorLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t dir = image_direction(c, w), frame = w->frame_tick;
    switch (w->action_state) {
    case WalkerActionDying: case AnimalActionKilled:
        w->image_id = c->image_groups[HYENA_DEATH][0] + (w->wait_ticks >= 6 ? 5 : w->wait_ticks);
        break;
    case AnimalActionIdle:
        w->image_id = c->image_groups[HYENA_WALK][0] + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionHuntMoving: case PredatorActionFollowing:
        w->image_id = c->image_groups[HYENA_WALK][0] + frame * 8 + dir;
        break;
    case AnimalActionResting:
        w->image_id = c->image_groups[HYENA_REST][0] + frame * 8 + dir;
        break;
    case WalkerActionFighting:
        w->image_id = c->image_groups[HYENA_ATTACK][0] + frame * 8 + dir;
        break;
    case PredatorActionHunting:
        w->image_id = c->image_groups[HYENA_HOWL][0] + dir;
        break;
    case PredatorActionMovingAlt2:
        w->image_id = c->image_groups[HYENA_HOWL][0] + frame * 8 + dir;
        break;
    default:
        break;
    }
}

/* Asp (walk 659, scorpion 669) and scorpion share one image layout. */
static void small_stalker_image(const PharaohPredatorLive *c, int32_t walk, int choose_walks)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t dir = image_direction(c, w), frame = w->frame_tick;
    switch (w->action_state) {
    case WalkerActionDying: case AnimalActionKilled:
        w->image_id = c->image_groups[walk + 3][0] + (w->wait_ticks >= 6 ? 5 : w->wait_ticks);
        break;
    case AnimalActionIdle:
        if (choose_walks) w->image_id = c->image_groups[walk][0] + frame * 8 + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionHuntMoving: case PredatorActionFollowing:
        w->image_id = c->image_groups[walk][0] + frame * 8 + dir;
        break;
    case WalkerActionFighting:
        w->image_id = c->image_groups[walk + 1][0] + frame * 8 + dir;
        break;
    case PredatorActionHunting:
        w->image_id = c->image_groups[walk + 4][0] + dir;
        break;
    case AnimalActionResting: case PredatorActionMovingAlt2:
        w->image_id = c->image_groups[walk + 4][0] + frame * 8 + dir;
        break;
    default:
        break;
    }
}

static void asp_image(const PharaohPredatorLive *c)
{
    small_stalker_image(c, ASP_WALK, 0);
}

static void scorpion_image(const PharaohPredatorLive *c)
{
    small_stalker_image(c, SCORPION_WALK, 1);
}

static void lion_image(const PharaohPredatorLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t dir = image_direction(c, w), frame = w->frame_tick;
    switch (w->action_state) {
    case WalkerActionDying: case AnimalActionKilled:
        w->image_id = c->image_groups[LION_DEATH][0] +
            (w->wait_ticks >= 6 ? 5 : w->wait_ticks) * 8 + dir;
        break;
    case AnimalActionIdle:
        w->image_id = c->image_groups[LION_WALK][0] + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionHuntMoving: case PredatorActionFollowing:
    case PredatorActionWandering:
        w->image_id = c->image_groups[LION_WALK][0] + frame * 8 + dir;
        break;
    case AnimalActionResting:
        w->image_id = c->image_groups[LION_REST][0] + frame * 8 + dir;
        break;
    case WalkerActionFighting:
        w->image_id = c->image_groups[LION_ATTACK][0] + frame * 8 + dir;
        break;
    case PredatorActionMovingAlt2: case PredatorActionHunting:
        w->image_id = c->image_groups[LION_SIT][0] + frame / 2 * 8 + dir;
        break;
    default:
        break;
    }
}

static const StalkerProfile hyena_profile = {0, 6, 1, 6, 6, 1, 1, 12, 12, 1, 0, 0, 100,
    100, 150, 100, 150, 0, hyena_image};
static const StalkerProfile asp_profile = {3, 6, 0, 6, 6, 1, 1, 12, 12, 0, 1, 1, 0,
    100, 50, 100, 0, 0, asp_image};
static const StalkerProfile lion_profile = {1, 11, 0, 8, 10, 11, 8, 0, 11, 1, 0, 0, 200,
    200, 150, 200, 150, 1, lion_image};
static const StalkerProfile scorpion_profile = {2, 6, 0, 6, 6, 1, 1, 12, 12, 0, 1, 1, 0,
    100, 0, 100, 0, 0, scorpion_image};

static void stalker_action(const PharaohPredatorLive *c, const StalkerProfile *p)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    int16_t *animals = &((PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player)->animal_count;
    const uint16_t count = (uint16_t)((uint16_t)*animals + 1u);
    int completed = 0;
    int16_t herd, leader;

    w->frame_tick = w->frame_tick + 1;
    if (w->frame_tick >= w->frames_per_image) {
        w->frame_tick = 0;
        w->animation_frame++;
        completed = 1;
    }
    w->terrain_usage = 5;
    *animals = (int16_t)count;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    herd = w->formation_id_60;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    switch (w->action_state) {
    case WalkerActionFighting:
        w->frames_per_image = p->melee_cycle;
        c->sound(c->user_data, id, p->melee_sound, 2);
        c->melee(c->user_data, *c->current_walker);
        break;
    case WalkerActionDying:
        w->frames_per_image = 6;
        c->corpse_tick(c->user_data, id);
        break;
    case AnimalActionHidden:
        if (--w->wait_ticks <= 0) {
            w->frame_tick = 0;
            w->frames_per_image = 8;
            w->action_state = AnimalActionIdle;
        }
        w->image_id = 0;
        return;
    case AnimalActionIdle:
        w->frames_per_image = p->choose_cycle;
        w->direction = w->previous_direction;
        stalker_rest(c, w, p->choose_mod, p->choose_add, 0);
        break;
    case PredatorActionMovingAlt2:
        w->frames_per_image = p->sit_cycle;
        if (--w->wait_ticks <= 0) w->action_state = AnimalActionIdle;
        break;
    case AnimalActionResting:
        w->frames_per_image = p->rest_cycle;
        if (--w->wait_ticks <= 0) {
            if (leave_for_spot(c, c->far_offsets, herd, 0)) {
                if (p->frame_reset) current(c)->frame_tick = 0;
            } else {
                stalker_failed_trip(c, p);
            }
        }
        c->hunt(c->user_data, *c->current_walker);
        break;
    case PredatorActionWandering:
        w->frames_per_image = p->wander_cycle;
        if (!leave_for_spot(c, c->far_offsets, herd, 0)) {
            current(c)->action_state = AnimalActionResting;
            stalker_failed_trip(c, p);
        }
        break;
    case PredatorActionHunting:
        w->frames_per_image = p->howl_cycle;
        c->hunt(c->user_data, id);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt:
        if (p->move_cycle != 0) w->frames_per_image = p->move_cycle;
        move(c, speed);
        w = current(c);
        if (w->direction == RouteFinished) {
            detach(c);
        } else if (w->direction == RouteLost) {
            w->direction = w->previous_direction;
            w->action_state = AnimalActionIdle;
            w->wait_ticks = (int16_t)(w->animal_rest_units * 5);
        } else if (w->direction == RouteReached) {
            w->direction = w->previous_direction;
            stalker_rest(c, w, p->arrive_mod, p->arrive_add, p->lion_cycles);
            if (p->frame_reset) w->frame_tick = 0;
        }
        break;
    case PredatorActionFollowing:
        w->frames_per_image = p->chase_cycle;
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0 && completed) {
            w->wait_ticks = 0;
            w->attack_timer = 0;
            w->action_state = PredatorActionWandering;
            break;
        }
        if (completed) (void)follow_leader(c, leader);
        move(c, speed);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteReached || w->direction == RouteLost) start_wandering(w);
        break;
    case PredatorActionHuntMoving:
        w->frames_per_image = p->chase_cycle;
        move(c, speed * 2);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteReached || w->direction == RouteLost) start_wandering(w);
        if (completed) c->hunt(c->user_data, *c->current_walker);
        break;
    case AnimalActionKilled:
        w->frames_per_image = 6;
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        w = current(c);
        if (++w->wait_ticks > 500) w->action_state = WalkerActionDying;
        break;
    default:
        w->frames_per_image = p->default_cycle;
        w->action_state = AnimalActionIdle;
        break;
    }
    p->image(c);
}

void pharaoh_walker_hyena_action_live(const PharaohPredatorLive *c) /* 0x0049DC50 */
{
    stalker_action(c, &hyena_profile);
}

void pharaoh_walker_asp_action_live(const PharaohPredatorLive *c) /* 0x004A1130 */
{
    stalker_action(c, &asp_profile);
}

void pharaoh_walker_lion_action_live(const PharaohPredatorLive *c) /* 0x004A04D0 */
{
    stalker_action(c, &lion_profile);
}

void pharaoh_walker_scorpion_action_live(const PharaohPredatorLive *c) /* 0x0049F710 */
{
    stalker_action(c, &scorpion_profile);
}

/* ---- hippo, type 84 ---- */

static int leader_active(const PharaohPredatorLive *c, int16_t leader)
{
    const PharaohWalkerQueryRecord *l = &c->walkers[leader];
    return leader != 0 && l->action_state != WalkerActionDying && l->state == WalkerStateAlive;
}

static int leader_moved(const PharaohPredatorLive *c, int16_t leader)
{
    const PharaohWalkerQueryRecord *l = &c->walkers[leader];
    const PharaohWalkerQueryRecord *w = current(c);
    return l->x != w->destination_x || l->y != w->destination_y;
}

static void copy_leader(const PharaohPredatorLive *c, int16_t leader)
{
    const PharaohWalkerQueryRecord *l = &c->walkers[leader];
    PharaohWalkerQueryRecord *w;
    detach(c);
    w = current(c);
    w->destination_x = l->x;
    w->destination_y = l->y;
}

static void hippo_image(const PharaohPredatorLive *c, int surrounded)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t frame = w->frame_tick;
    int32_t dir;
    if (*c->side_show) {
        if (w->action_state != WalkerActionDying && w->action_state != AnimalActionKilled) {
            w->frames_per_image = 14;
            w->image_id = w->frame_tick + c->image_groups[HIPPO_SIDE_SHOW][0] + 5;
        } else {
            w->frames_per_image = 18;
            w->image_id = c->image_groups[HIPPO_SIDE_SHOW][0] +
                (w->wait_ticks >= 18 ? 36 : w->wait_ticks + 19);
        }
        return;
    }
    dir = (int8_t)w->direction - *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    switch (w->action_state) {
    case WalkerActionDying: case AnimalActionKilled:
        if (surrounded)
            w->image_id = c->image_groups[CROC_DEATH_WATER][0] +
                (w->wait_ticks >= 23 ? 22 : w->wait_ticks);
        else
            w->image_id = c->image_groups[HIPPO_DEATH][0] + (w->wait_ticks >= 8 ? 7 : w->wait_ticks);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2: case PredatorActionFollowing:
        w->image_id = c->image_groups[surrounded ? HIPPO_SWIM : HIPPO_WALK][0] + frame * 8 + dir;
        break;
    case PredatorActionChasing:
        w->image_id = c->image_groups[surrounded ? HIPPO_SWIM : HIPPO_RUN][0] + frame * 8 + dir;
        break;
    case AnimalActionIdle: case PredatorActionWandering:
        w->image_id = c->image_groups[surrounded ? HIPPO_SWIM_IDLE : HIPPO_WALK][0] + dir;
        break;
    case PredatorActionYawning:
        if (surrounded) w->image_id = c->image_groups[HIPPO_DIVE][0] + frame * 8 + dir;
        else w->image_id = c->image_groups[HIPPO_WALK][0] + dir;
        break;
    default:
        w->image_id = c->image_groups[surrounded ? HIPPO_SWIM_IDLE : HIPPO_IDLE][0] + frame * 8 + dir;
        break;
    }
}

void pharaoh_walker_hippo_action_live(const PharaohPredatorLive *c) /* 0x0049E8B0 */
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = current(c);
    int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    int16_t *animals = &((PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player)->animal_count;
    uint16_t count;
    int completed = 0, surrounded;
    int16_t herd, leader;

    w->frame_tick = w->frame_tick + 1;
    if (w->frame_tick >= w->frames_per_image) {
        w->frame_tick = 0;
        w->animation_frame++;
        completed = 1;
    }
    w->terrain_usage = 6;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    herd = w->formation_id_60;
    surrounded = surrounded_by_water(c, w->grid_offset);
    count = (uint16_t)((uint16_t)*animals + 1u);
    *animals = (int16_t)count;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    switch (w->action_state) {
    case WalkerActionFighting:
        c->sound(c->user_data, id, 6, 2);
        c->melee(c->user_data, *c->current_walker);
        break;
    case WalkerActionDying:
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        current(c)->frames_per_image = 8;
        c->corpse_tick(c->user_data, *c->current_walker);
        break;
    case AnimalActionHidden:
        if (--w->wait_ticks <= 0) {
            w->frame_tick = 0;
            w->frames_per_image = 8;
            w->action_state = AnimalActionIdle;
        }
        w->image_id = 0;
        return;
    case PredatorActionYawning:
        if (w->frame_tick == w->frames_per_image >> 1) {
            if (--w->wait_ticks > 0) w->frame_tick = (w->frames_per_image >> 1) - 1;
        } else if (completed) {
            c->fallback(c->user_data, id);
        }
        break;
    case AnimalActionIdle:
        c->fallback(c->user_data, id);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2:
        move(c, speed_for(speed, surrounded));
        w = current(c);
        if (w->direction == RouteFinished) {
            detach(c);
        } else if (w->direction == RouteLost || w->direction == RouteReached) {
            w->direction = w->previous_direction;
            c->fallback(c->user_data, *c->current_walker);
        }
        break;
    case AnimalActionResting:
        if (--w->wait_ticks <= 0) {
            if (leave_for_spot(c, c->spot_offsets, herd, 0)) {
                c->hunt(c->user_data, *c->current_walker);
                break;
            }
            current(c)->wait_ticks = 100;
        }
        c->hunt(c->user_data, *c->current_walker);
        break;
    case PredatorActionHunting:
        c->hunt(c->user_data, id);
        break;
    case PredatorActionWandering:
        if (leave_for_spot(c, c->spot_offsets, herd, 0)) break;
        if (leave_for_spot(c, c->spot_offsets, herd, 1)) break;
        current(c)->state = STATE_DEAD;
        return;
    case PredatorActionChasing:
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0) {
            w->attack_timer = 0;
            w->action_state = PredatorActionWandering;
            break;
        }
        if (leader_active(c, leader)) {
            if (completed && leader_moved(c, leader)) copy_leader(c, leader);
        } else {
            w->direction = w->previous_direction;
            c->search_target(c->user_data, id);
        }
        move(c, surrounded ? speed : speed * 2);
        w = current(c);
        if (w->direction == RouteFinished) {
            detach(c);
        } else if (w->direction == RouteLost) {
            w->direction = w->previous_direction;
            w->attack_timer = 0;
            w->action_state = PredatorActionWandering;
        } else if (w->direction == RouteReached) {
            if (leader != 0 && leader_moved(c, leader) && leader_active(c, leader)) {
                copy_leader(c, leader);
            } else {
                w->direction = w->previous_direction;
                c->search_target(c->user_data, *c->current_walker);
            }
        }
        break;
    case PredatorActionFollowing:
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0) {
            w->attack_timer = 0;
            w->action_state = PredatorActionWandering;
            break;
        }
        if (completed && leader != 0 && leader_moved(c, leader)) copy_leader(c, leader);
        move(c, speed_for(speed, surrounded));
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteLost) start_wandering(w);
        else if (w->direction == RouteReached) {
            if (leader != 0 && leader_moved(c, leader)) copy_leader(c, leader);
            else start_wandering(w);
        }
        break;
    case PredatorActionHuntMoving:
        move(c, speed_for(speed, surrounded));
        c->hunt(c->user_data, *c->current_walker);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteLost || w->direction == RouteReached) start_wandering(w);
        break;
    case AnimalActionKilled:
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        w = current(c);
        if (++w->wait_ticks > 500) w->action_state = WalkerActionDying;
        break;
    default:
        w->action_state = AnimalActionIdle;
        break;
    }
    hippo_image(c, surrounded);
}
