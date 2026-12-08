/* Predator walker actions. */
#include "pharaoh/walker/predator_live.h"

#include "pharaoh/core/native_field_view.h"

#include <string.h>

enum {
    FRAME_COUNT = 0x144, FRAME = 0x148, /* walker DWORDs */
    FORMATION_STRIDE = 144, HOME_X = 0x36, HOME_Y = 0x38, DESTINATION_X = 0x3a,
    DESTINATION_Y = 0x3c, PLAYER_STRIDE = 0x49d8, PLAYER_ANIMALS = 0x447a, MAP_WIDTH = 228,
    STATE_DEAD = 2, RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    ACTION_CORPSE = 4, ACTION_MELEE = 5, ACTION_CHOOSE = 8, ACTION_MOVE_A = 9,
    ACTION_MOVE_B = 10, ACTION_DYING = 12, ACTION_HUNT_MOVE = 13, ACTION_REST = 18,
    ACTION_MOVE_C = 19, ACTION_HUNT = 20, ACTION_FOLLOW = 21, ACTION_WANDER = 23,
    ACTION_HIDDEN = 24,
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
    LION_SIT = 668, SCORPION_WALK = 669,
    ACTION_CHASE = 25, ACTION_YAWN = 26
};

static PharaohWalkerQueryRecord *current(const PharaohPredatorLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t get(const PharaohWalkerQueryRecord *w, size_t offset)
{
    return pharaoh_nv_i32((const uint8_t *)w, offset);
}

static void set(PharaohWalkerQueryRecord *w, size_t offset, int32_t value)
{
    pharaoh_nv_set_i32((uint8_t *)w, offset, value);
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
static int leave_for_spot(const PharaohPredatorLive *c, const int32_t (*offsets)[2], int16_t herd,
    size_t px, size_t py)
{
    const uint8_t *formation = c->formations + (ptrdiff_t)herd * FORMATION_STRIDE;
    const int16_t x = pharaoh_nv_i16(formation, px), y = pharaoh_nv_i16(formation, py);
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
    w->action_state = ACTION_MOVE_A;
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
    w->action_state = ACTION_WANDER;
    w->wait_ticks = (int16_t)(((const uint8_t *)w)[0x62] * 5);
}

static void crocodile_image(const PharaohPredatorLive *c, int surrounded)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t frame = get(w, FRAME);
    int32_t dir = (int8_t)w->direction - *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    switch (w->action_state) {
    case ACTION_CORPSE:
        if (surrounded)
            w->image_id = c->image_groups[CROC_DEATH_WATER][0] +
                (w->wait_ticks >= 23 ? 22 : w->wait_ticks);
        else
            w->image_id = c->image_groups[CROC_DEATH][0] + (w->wait_ticks >= 8 ? 7 : w->wait_ticks);
        break;
    case ACTION_MELEE:
        w->image_id = c->image_groups[CROC_ATTACK][0] + frame * 8 + dir;
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B: case ACTION_MOVE_C: case ACTION_FOLLOW:
        w->image_id = c->image_groups[surrounded ? CROC_SWIM : CROC_WALK][0] + frame * 8 + dir;
        break;
    case ACTION_WANDER:
        w->image_id = c->image_groups[CROC_WALK][0] + frame * 8 + dir;
        break;
    case ACTION_CHOOSE:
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
    int32_t speed = c->walker_type_stats[w->type * 14 + 7];
    uint8_t *animals = c->players + (size_t)*c->current_player * PLAYER_STRIDE + PLAYER_ANIMALS;
    const uint16_t count = (uint16_t)(pharaoh_nv_u16(animals, 0) + 1u);
    int completed = 0, surrounded;
    int16_t herd, leader;

    set(w, FRAME, get(w, FRAME) + 1);
    surrounded = surrounded_by_water(c, w->grid_offset);
    if (surrounded) set(w, FRAME_COUNT, 11);
    if (get(w, FRAME) >= get(w, FRAME_COUNT)) {
        set(w, FRAME, 0);
        w->animation_frame++;
        completed = 1;
    }
    w->terrain_usage = 6;
    memcpy(animals, &count, sizeof count);
    w->use_cross_country = 0;
    w->is_ghost = 0;
    herd = w->formation_id_60;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    switch (w->action_state) {
    case ACTION_MELEE:
        c->sound(c->user_data, id, 7, 2);
        set(current(c), FRAME_COUNT, 7);
        c->melee(c->user_data, *c->current_walker);
        break;
    case ACTION_CORPSE:
        set(w, FRAME_COUNT, 8);
        c->corpse_tick(c->user_data, id);
        break;
    case ACTION_HIDDEN:
        if (--w->wait_ticks <= 0) {
            set(w, FRAME, 0);
            set(w, FRAME_COUNT, 8);
            w->action_state = ACTION_CHOOSE;
        }
        w->image_id = 0;
        return;
    case ACTION_CHOOSE:
        c->choose_action(c->user_data, id);
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B: case ACTION_MOVE_C:
        move(c, speed_for(speed, surrounded));
        w = current(c);
        if (w->direction == RouteFinished) {
            detach(c);
        } else if (w->direction == RouteLost || w->direction == RouteReached) {
            w->direction = w->previous_direction;
            c->choose_action(c->user_data, *c->current_walker);
        }
        break;
    case ACTION_REST:
        if (--w->wait_ticks <= 0 && !leave_for_spot(c, c->spot_offsets, herd, DESTINATION_X, DESTINATION_Y))
            current(c)->wait_ticks = 100;
        if (completed) c->hunt(c->user_data, *c->current_walker);
        break;
    case ACTION_HUNT:
        c->hunt(c->user_data, id);
        break;
    case ACTION_WANDER:
        if (leave_for_spot(c, c->spot_offsets, herd, DESTINATION_X, DESTINATION_Y)) break;
        if (leave_for_spot(c, c->spot_offsets, herd, HOME_X, HOME_Y)) break;
        current(c)->state = STATE_DEAD;
        return;
    case ACTION_FOLLOW:
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0) {
            w->attack_timer = 0;
            w->action_state = ACTION_WANDER;
            break;
        }
        (void)follow_leader(c, leader);
        move(c, speed_for(speed, surrounded));
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteLost) start_wandering(w);
        else if (w->direction == RouteReached && !follow_leader(c, leader)) start_wandering(current(c));
        break;
    case ACTION_HUNT_MOVE:
        move(c, speed_for(speed, surrounded));
        c->hunt(c->user_data, *c->current_walker);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteLost || w->direction == RouteReached) start_wandering(w);
        break;
    case ACTION_DYING:
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        w = current(c);
        if (++w->wait_ticks > 500) w->action_state = ACTION_CORPSE;
        break;
    default:
        w->action_state = ACTION_CHOOSE;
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
        w->action_state = ACTION_REST;
        if (lion_cycles) set(w, FRAME_COUNT, 10);
    } else {
        w->action_state = ACTION_MOVE_C;
        if (lion_cycles) set(w, FRAME_COUNT, 4);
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
    if (get(w, FRAME) >= get(w, FRAME_COUNT) || get(w, FRAME) < 0) set(w, FRAME, 0);
    dir = (int8_t)w->direction - *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    return dir;
}

static void hyena_image(const PharaohPredatorLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t dir = image_direction(c, w), frame = get(w, FRAME);
    switch (w->action_state) {
    case ACTION_CORPSE: case ACTION_DYING:
        w->image_id = c->image_groups[HYENA_DEATH][0] + (w->wait_ticks >= 6 ? 5 : w->wait_ticks);
        break;
    case ACTION_CHOOSE:
        w->image_id = c->image_groups[HYENA_WALK][0] + dir;
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B: case ACTION_HUNT_MOVE: case ACTION_FOLLOW:
        w->image_id = c->image_groups[HYENA_WALK][0] + frame * 8 + dir;
        break;
    case ACTION_REST:
        w->image_id = c->image_groups[HYENA_REST][0] + frame * 8 + dir;
        break;
    case ACTION_MELEE:
        w->image_id = c->image_groups[HYENA_ATTACK][0] + frame * 8 + dir;
        break;
    case ACTION_HUNT:
        w->image_id = c->image_groups[HYENA_HOWL][0] + dir;
        break;
    case ACTION_MOVE_C:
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
    const int32_t dir = image_direction(c, w), frame = get(w, FRAME);
    switch (w->action_state) {
    case ACTION_CORPSE: case ACTION_DYING:
        w->image_id = c->image_groups[walk + 3][0] + (w->wait_ticks >= 6 ? 5 : w->wait_ticks);
        break;
    case ACTION_CHOOSE:
        if (choose_walks) w->image_id = c->image_groups[walk][0] + frame * 8 + dir;
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B: case ACTION_HUNT_MOVE: case ACTION_FOLLOW:
        w->image_id = c->image_groups[walk][0] + frame * 8 + dir;
        break;
    case ACTION_MELEE:
        w->image_id = c->image_groups[walk + 1][0] + frame * 8 + dir;
        break;
    case ACTION_HUNT:
        w->image_id = c->image_groups[walk + 4][0] + dir;
        break;
    case ACTION_REST: case ACTION_MOVE_C:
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
    const int32_t dir = image_direction(c, w), frame = get(w, FRAME);
    switch (w->action_state) {
    case ACTION_CORPSE: case ACTION_DYING:
        w->image_id = c->image_groups[LION_DEATH][0] +
            (w->wait_ticks >= 6 ? 5 : w->wait_ticks) * 8 + dir;
        break;
    case ACTION_CHOOSE:
        w->image_id = c->image_groups[LION_WALK][0] + dir;
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B: case ACTION_HUNT_MOVE: case ACTION_FOLLOW:
    case ACTION_WANDER:
        w->image_id = c->image_groups[LION_WALK][0] + frame * 8 + dir;
        break;
    case ACTION_REST:
        w->image_id = c->image_groups[LION_REST][0] + frame * 8 + dir;
        break;
    case ACTION_MELEE:
        w->image_id = c->image_groups[LION_ATTACK][0] + frame * 8 + dir;
        break;
    case ACTION_MOVE_C: case ACTION_HUNT:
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
    const int32_t speed = c->walker_type_stats[w->type * 14 + 7];
    uint8_t *animals = c->players + (size_t)*c->current_player * PLAYER_STRIDE + PLAYER_ANIMALS;
    const uint16_t count = (uint16_t)(pharaoh_nv_u16(animals, 0) + 1u);
    int completed = 0;
    int16_t herd, leader;

    set(w, FRAME, get(w, FRAME) + 1);
    if (get(w, FRAME) >= get(w, FRAME_COUNT)) {
        set(w, FRAME, 0);
        w->animation_frame++;
        completed = 1;
    }
    w->terrain_usage = 5;
    memcpy(animals, &count, sizeof count);
    w->use_cross_country = 0;
    w->is_ghost = 0;
    herd = w->formation_id_60;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    switch (w->action_state) {
    case ACTION_MELEE:
        set(w, FRAME_COUNT, p->melee_cycle);
        c->sound(c->user_data, id, p->melee_sound, 2);
        c->melee(c->user_data, *c->current_walker);
        break;
    case ACTION_CORPSE:
        set(w, FRAME_COUNT, 6);
        c->corpse_tick(c->user_data, id);
        break;
    case ACTION_HIDDEN:
        if (--w->wait_ticks <= 0) {
            set(w, FRAME, 0);
            set(w, FRAME_COUNT, 8);
            w->action_state = ACTION_CHOOSE;
        }
        w->image_id = 0;
        return;
    case ACTION_CHOOSE:
        set(w, FRAME_COUNT, p->choose_cycle);
        w->direction = w->previous_direction;
        stalker_rest(c, w, p->choose_mod, p->choose_add, 0);
        break;
    case ACTION_MOVE_C:
        set(w, FRAME_COUNT, p->sit_cycle);
        if (--w->wait_ticks <= 0) w->action_state = ACTION_CHOOSE;
        break;
    case ACTION_REST:
        set(w, FRAME_COUNT, p->rest_cycle);
        if (--w->wait_ticks <= 0) {
            if (leave_for_spot(c, c->far_offsets, herd, DESTINATION_X, DESTINATION_Y)) {
                if (p->frame_reset) set(current(c), FRAME, 0);
            } else {
                stalker_failed_trip(c, p);
            }
        }
        c->hunt(c->user_data, *c->current_walker);
        break;
    case ACTION_WANDER:
        set(w, FRAME_COUNT, p->wander_cycle);
        if (!leave_for_spot(c, c->far_offsets, herd, DESTINATION_X, DESTINATION_Y)) {
            current(c)->action_state = ACTION_REST;
            stalker_failed_trip(c, p);
        }
        break;
    case ACTION_HUNT:
        set(w, FRAME_COUNT, p->howl_cycle);
        c->hunt(c->user_data, id);
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B:
        if (p->move_cycle != 0) set(w, FRAME_COUNT, p->move_cycle);
        move(c, speed);
        w = current(c);
        if (w->direction == RouteFinished) {
            detach(c);
        } else if (w->direction == RouteLost) {
            w->direction = w->previous_direction;
            w->action_state = ACTION_CHOOSE;
            w->wait_ticks = (int16_t)(((const uint8_t *)w)[0x62] * 5);
        } else if (w->direction == RouteReached) {
            w->direction = w->previous_direction;
            stalker_rest(c, w, p->arrive_mod, p->arrive_add, p->lion_cycles);
            if (p->frame_reset) set(w, FRAME, 0);
        }
        break;
    case ACTION_FOLLOW:
        set(w, FRAME_COUNT, p->chase_cycle);
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0 && completed) {
            w->wait_ticks = 0;
            w->attack_timer = 0;
            w->action_state = ACTION_WANDER;
            break;
        }
        if (completed) (void)follow_leader(c, leader);
        move(c, speed);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteReached || w->direction == RouteLost) start_wandering(w);
        break;
    case ACTION_HUNT_MOVE:
        set(w, FRAME_COUNT, p->chase_cycle);
        move(c, speed * 2);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteReached || w->direction == RouteLost) start_wandering(w);
        if (completed) c->hunt(c->user_data, *c->current_walker);
        break;
    case ACTION_DYING:
        set(w, FRAME_COUNT, 6);
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        w = current(c);
        if (++w->wait_ticks > 500) w->action_state = ACTION_CORPSE;
        break;
    default:
        set(w, FRAME_COUNT, p->default_cycle);
        w->action_state = ACTION_CHOOSE;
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
    return leader != 0 && l->action_state != ACTION_CORPSE && l->state == 1;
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
    const int32_t frame = get(w, FRAME);
    int32_t dir;
    if (*c->side_show) {
        if (w->action_state != ACTION_CORPSE && w->action_state != ACTION_DYING) {
            set(w, FRAME_COUNT, 14);
            w->image_id = get(w, FRAME) + c->image_groups[HIPPO_SIDE_SHOW][0] + 5;
        } else {
            set(w, FRAME_COUNT, 18);
            w->image_id = c->image_groups[HIPPO_SIDE_SHOW][0] +
                (w->wait_ticks >= 18 ? 36 : w->wait_ticks + 19);
        }
        return;
    }
    dir = (int8_t)w->direction - *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    switch (w->action_state) {
    case ACTION_CORPSE: case ACTION_DYING:
        if (surrounded)
            w->image_id = c->image_groups[CROC_DEATH_WATER][0] +
                (w->wait_ticks >= 23 ? 22 : w->wait_ticks);
        else
            w->image_id = c->image_groups[HIPPO_DEATH][0] + (w->wait_ticks >= 8 ? 7 : w->wait_ticks);
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B: case ACTION_MOVE_C: case ACTION_FOLLOW:
        w->image_id = c->image_groups[surrounded ? HIPPO_SWIM : HIPPO_WALK][0] + frame * 8 + dir;
        break;
    case ACTION_CHASE:
        w->image_id = c->image_groups[surrounded ? HIPPO_SWIM : HIPPO_RUN][0] + frame * 8 + dir;
        break;
    case ACTION_CHOOSE: case ACTION_WANDER:
        w->image_id = c->image_groups[surrounded ? HIPPO_SWIM_IDLE : HIPPO_WALK][0] + dir;
        break;
    case ACTION_YAWN:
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
    int32_t speed = c->walker_type_stats[w->type * 14 + 7];
    uint8_t *animals = c->players + (size_t)*c->current_player * PLAYER_STRIDE + PLAYER_ANIMALS;
    uint16_t count;
    int completed = 0, surrounded;
    int16_t herd, leader;

    set(w, FRAME, get(w, FRAME) + 1);
    if (get(w, FRAME) >= get(w, FRAME_COUNT)) {
        set(w, FRAME, 0);
        w->animation_frame++;
        completed = 1;
    }
    w->terrain_usage = 6;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    herd = w->formation_id_60;
    surrounded = surrounded_by_water(c, w->grid_offset);
    count = (uint16_t)(pharaoh_nv_u16(animals, 0) + 1u);
    memcpy(animals, &count, sizeof count);
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    switch (w->action_state) {
    case ACTION_MELEE:
        c->sound(c->user_data, id, 6, 2);
        c->melee(c->user_data, *c->current_walker);
        break;
    case ACTION_CORPSE:
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        set(current(c), FRAME_COUNT, 8);
        c->corpse_tick(c->user_data, *c->current_walker);
        break;
    case ACTION_HIDDEN:
        if (--w->wait_ticks <= 0) {
            set(w, FRAME, 0);
            set(w, FRAME_COUNT, 8);
            w->action_state = ACTION_CHOOSE;
        }
        w->image_id = 0;
        return;
    case ACTION_YAWN:
        if (get(w, FRAME) == get(w, FRAME_COUNT) >> 1) {
            if (--w->wait_ticks > 0) set(w, FRAME, (get(w, FRAME_COUNT) >> 1) - 1);
        } else if (completed) {
            c->fallback(c->user_data, id);
        }
        break;
    case ACTION_CHOOSE:
        c->fallback(c->user_data, id);
        break;
    case ACTION_MOVE_A: case ACTION_MOVE_B: case ACTION_MOVE_C:
        move(c, speed_for(speed, surrounded));
        w = current(c);
        if (w->direction == RouteFinished) {
            detach(c);
        } else if (w->direction == RouteLost || w->direction == RouteReached) {
            w->direction = w->previous_direction;
            c->fallback(c->user_data, *c->current_walker);
        }
        break;
    case ACTION_REST:
        if (--w->wait_ticks <= 0) {
            if (leave_for_spot(c, c->spot_offsets, herd, DESTINATION_X, DESTINATION_Y)) {
                c->hunt(c->user_data, *c->current_walker);
                break;
            }
            current(c)->wait_ticks = 100;
        }
        c->hunt(c->user_data, *c->current_walker);
        break;
    case ACTION_HUNT:
        c->hunt(c->user_data, id);
        break;
    case ACTION_WANDER:
        if (leave_for_spot(c, c->spot_offsets, herd, DESTINATION_X, DESTINATION_Y)) break;
        if (leave_for_spot(c, c->spot_offsets, herd, HOME_X, HOME_Y)) break;
        current(c)->state = STATE_DEAD;
        return;
    case ACTION_CHASE:
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0) {
            w->attack_timer = 0;
            w->action_state = ACTION_WANDER;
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
            w->action_state = ACTION_WANDER;
        } else if (w->direction == RouteReached) {
            if (leader != 0 && leader_moved(c, leader) && leader_active(c, leader)) {
                copy_leader(c, leader);
            } else {
                w->direction = w->previous_direction;
                c->search_target(c->user_data, *c->current_walker);
            }
        }
        break;
    case ACTION_FOLLOW:
        leader = w->entertainment_building_id;
        if (--w->wait_ticks <= 0) {
            w->attack_timer = 0;
            w->action_state = ACTION_WANDER;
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
    case ACTION_HUNT_MOVE:
        move(c, speed_for(speed, surrounded));
        c->hunt(c->user_data, *c->current_walker);
        w = current(c);
        if (w->direction == RouteFinished) detach(c);
        else if (w->direction == RouteLost || w->direction == RouteReached) start_wandering(w);
        break;
    case ACTION_DYING:
        if (w->wait_ticks == 0) c->die_sound(c->user_data, id);
        w = current(c);
        if (++w->wait_ticks > 500) w->action_state = ACTION_CORPSE;
        break;
    default:
        w->action_state = ACTION_CHOOSE;
        break;
    }
    hippo_image(c, surrounded);
}
