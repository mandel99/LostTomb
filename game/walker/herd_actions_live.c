/* Herd animal walker actions. */
#include "pharaoh/walker/herd_actions_live.h"

#include "pharaoh/core/native_field_view.h"

enum {
    HUNTER_BUILDING = 0x138, FRAME_COUNT = 0x144, FRAME = 0x148, /* walker DWORDs */
    FORMATION_STRIDE = 144, DESTINATION_X = 0x3a, DESTINATION_Y = 0x3c,
    PLAYER_STRIDE = 0x49d8, PLAYER_ANIMALS = 0x447a,
    HUNTING_LODGE = 0x73, STATE_DEAD = 2,
    ACTION_CORPSE = 4, ACTION_MELEE = 5, ACTION_CHOOSE = 8, ACTION_MOVE_A = 9,
    ACTION_MOVE_B = 10, ACTION_DYING = 12, ACTION_ALERT_A = 14, ACTION_ALERT_B = 15,
    ACTION_FLEE_A = 16, ACTION_FLEE_B = 17, ACTION_GRAZE_A = 18, ACTION_GRAZE_B = 19,
    ACTION_HIDDEN = 24
};

typedef struct HerdImages {
    int16_t walk, death, attack, graze_a, graze_b, run;
} HerdImages;

static const HerdImages ostrich_images = {195, 196, 197, 198, 199, 195};
static const HerdImages antelope_images = {607, 608, 609, 610, 611, 612};

static PharaohWalkerQueryRecord *current(const PharaohHerdAnimalContext *c)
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

/* Shared entry: 1 when the animation cycle has just ended. */
static int begin(const PharaohHerdAnimalContext *c, PharaohWalkerQueryRecord *w)
{
    uint8_t *animals = c->players + (size_t)*c->current_player * PLAYER_STRIDE + PLAYER_ANIMALS;
    const PharaohBuildingTypeRecord *lodge;
    const uint16_t count = (uint16_t)(pharaoh_nv_u16(animals, 0) + 1u);

    w->terrain_usage = 5;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    memcpy(animals, &count, sizeof count);
    set(w, FRAME, get(w, FRAME) + 1);
    lodge = &c->buildings[get(w, HUNTER_BUILDING)];
    if (lodge->building_type != HUNTING_LODGE || ((const uint8_t *)lodge)[0xa6] == 0 ||
        lodge->state != 1 || lodge->num_workers == 0) set(w, HUNTER_BUILDING, 0);
    if (get(w, FRAME) < get(w, FRAME_COUNT)) return 0;
    set(w, FRAME, 0);
    w->animation_frame = (uint8_t)(w->animation_frame + 1u);
    return 1;
}

static void wait_from_random(const PharaohHerdAnimalContext *c, PharaohWalkerQueryRecord *w)
{
    pharaoh_random_generator_advance(&c->random);
    w->wait_ticks = (int16_t)(c->random.values->random_1_15_bit % 150u + 150u);
}

/* Action 8: choose a grazing animation and its length. */
static void choose_grazing(const PharaohHerdAnimalContext *c, PharaohWalkerQueryRecord *w)
{
    pharaoh_random_generator_advance(&c->random);
    w->action_state = (uint8_t)((~c->random.values->random_1_15_bit & 1u) | ACTION_GRAZE_A);
    set(w, FRAME, 0);
    set(w, FRAME_COUNT, 8);
    wait_from_random(c, w);
}

static void arrived(const PharaohHerdAnimalContext *c, PharaohWalkerQueryRecord *w)
{
    w->direction = w->previous_direction;
    pharaoh_random_generator_advance(&c->random);
    w->action_state = (c->random.values->random_1_15_bit & 1u) != 0 ?
        ACTION_GRAZE_A : ACTION_GRAZE_B;
    wait_from_random(c, w);
}

/* 1 when the animal set out for a tile near its herd's destination. */
static int leave_for_herd(const PharaohHerdAnimalContext *c, int16_t herd)
{
    const uint8_t *formation = c->formations + (ptrdiff_t)herd * FORMATION_STRIDE;
    const int16_t x = pharaoh_nv_i16(formation, DESTINATION_X);
    const int16_t y = pharaoh_nv_i16(formation, DESTINATION_Y);
    PharaohWalkerQueryRecord *w = current(c);
    int32_t spot;

    pharaoh_random_generator_advance(&c->random);
    spot = pharaoh_animal_find_candidate(c->candidate, x, y,
        (int32_t)(c->random.values->random_1_15_bit & 15u), w->x, w->y, 1);
    w = current(c);
    if (spot < 0 || spot >= 16) {
        w->wait_ticks = 100;
        return 0;
    }
    w->destination_x = (int16_t)(x + c->candidate->offsets[spot][0]);
    w->destination_y = (int16_t)(y + c->candidate->offsets[spot][1]);
    w->action_state = ACTION_MOVE_B;
    return 1;
}

static void stop_lost(PharaohWalkerQueryRecord *w)
{
    w->direction = w->previous_direction;
    w->action_state = ACTION_CHOOSE;
    w->wait_ticks = (int16_t)(((const uint8_t *)w)[0x62] * 5);
    set(w, FRAME, 0);
}

static void move(const PharaohHerdAnimalContext *c, uint32_t speed)
{
    pharaoh_walker_speed_schedule_live(c->speed, *c->current_walker, speed);
}

static void remove_route(const PharaohHerdAnimalContext *c)
{
    pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, *c->current_walker);
}

static void react(const PharaohHerdAnimalContext *c)
{
    c->react(c->user, *c->current_walker);
}

/* Actions the two animals share. Returns 1 when the action ends without an image. */
static int common_action(const PharaohHerdAnimalContext *c, PharaohWalkerQueryRecord *w,
    int due, uint32_t speed, int16_t herd, int ostrich)
{
    switch (w->action_state) {
    case ACTION_MELEE:
        set(w, FRAME_COUNT, 7);
        c->melee(c->user, *c->current_walker);
        break;
    case ACTION_CORPSE:
        set(w, FRAME_COUNT, 8);
        pharaoh_walker_wait_tick(c->walkers, *c->current_walker);
        break;
    case ACTION_CHOOSE:
        choose_grazing(c, w);
        return 1;
    case ACTION_MOVE_A:
    case ACTION_MOVE_B:
        set(w, FRAME_COUNT, 12);
        move(c, speed);
        w = current(c);
        if (w->direction == 9) {
            remove_route(c);
            if (ostrich) current(c)->direction = current(c)->previous_direction;
        } else if (w->direction == 10) {
            stop_lost(w);
            return 1;
        } else if (w->direction == 8) {
            arrived(c, w);
        }
        if (due) react(c);
        break;
    case ACTION_DYING:
        if (w->wait_ticks == 0) c->die_sound(c->user, *c->current_walker);
        w = current(c);
        w->wait_ticks = (int16_t)(w->wait_ticks + 1);
        if (w->wait_ticks > 500) w->action_state = ACTION_CORPSE;
        break;
    case ACTION_ALERT_A:
    case ACTION_ALERT_B:
        set(w, FRAME_COUNT, 1);
        react(c);
        break;
    case ACTION_GRAZE_A:
        set(w, FRAME_COUNT, 8);
        w->wait_ticks = (int16_t)(w->wait_ticks - 1);
        if (w->wait_ticks < 0) w->wait_ticks = 0;
        if (w->wait_ticks <= 0 && due && leave_for_herd(c, herd)) return 1;
        if (due) react(c);
        break;
    case ACTION_GRAZE_B:
        set(w, FRAME_COUNT, 8);
        w->wait_ticks = (int16_t)(w->wait_ticks - 1);
        if (w->wait_ticks <= 0) {
            if (due) {
                w->action_state = ACTION_GRAZE_A;
                return 1;
            }
        } else if (due) {
            react(c);
        }
        break;
    case ACTION_HIDDEN:
        w->wait_ticks = (int16_t)(w->wait_ticks - 1);
        if (w->wait_ticks <= 0) {
            set(w, FRAME, 0);
            set(w, FRAME_COUNT, 8);
            w->action_state = ACTION_CHOOSE;
        }
        w->image_id = 0;
        if (!ostrich) w->is_ghost = 1;
        return 1;
    default:
        w->action_state = ACTION_CHOOSE;
        break;
    }
    return 0;
}

static int flee(const PharaohHerdAnimalContext *c, PharaohWalkerQueryRecord *w, uint32_t speed,
    int ostrich)
{
    set(w, FRAME_COUNT, ostrich ? 12 : 8);
    set(w, FRAME, get(w, FRAME) + 1);
    if (get(w, FRAME) >= 12) set(w, FRAME, 0);
    move(c, speed * 2u);
    w = current(c);
    if (w->direction == 9) {
        remove_route(c);
        if (ostrich) {
            w = current(c);
            w->direction = w->previous_direction;
            w->action_state = ACTION_ALERT_A;
        }
        return 0;
    }
    if (w->direction == 10 && ostrich) {
        w->state = STATE_DEAD;
        return 1;
    }
    if (w->direction == 10 || w->direction == 8) {
        w->direction = w->previous_direction;
        w->action_state = ACTION_ALERT_A;
        set(w, FRAME, 0);
        return 1;
    }
    return 0;
}

static void update(const PharaohHerdAnimalContext *c, const HerdImages *images, int ostrich)
{
    PharaohWalkerQueryRecord *w = current(c);
    const uint32_t speed = (uint32_t)c->properties[w->type].speed;
    const int16_t herd = w->herd_target_id_60;
    const int due = begin(c, w);
    const int fleeing = w->action_state == ACTION_FLEE_A || w->action_state == ACTION_FLEE_B;
    int32_t direction, group;

    if (fleeing ? flee(c, w, speed, ostrich) : common_action(c, w, due, speed, herd, ostrich)) return;
    w = current(c);
    direction = (int32_t)(int8_t)w->direction - *c->view_orientation;
    if (direction < 0) direction += 8;
    if (ostrich) {
        while (direction < 0) direction += 8;
        while (direction >= 8) direction -= 8;
    }
    *c->image_direction = direction;
    if (ostrich) {
        if (get(w, FRAME) > get(w, FRAME_COUNT)) set(w, FRAME, get(w, FRAME) - get(w, FRAME_COUNT));
        if (get(w, FRAME) < 0) set(w, FRAME, 0);
    }
    switch (w->action_state) {
    case ACTION_CORPSE:
        w->image_id = c->image_groups[images->death][0] + 7;
        return;
    case ACTION_DYING:
        w->image_id = c->image_groups[images->death][0] + (w->wait_ticks < 8 ? w->wait_ticks : 7);
        return;
    case ACTION_ALERT_A:
    case ACTION_ALERT_B:
        w->image_id = c->image_groups[ostrich ? images->graze_b : images->walk][0] + direction;
        return;
    case ACTION_CHOOSE:
        if (!ostrich) {
            w->image_id = c->image_groups[images->walk][0] + direction;
            return;
        }
        group = images->graze_a;
        break;
    case ACTION_GRAZE_A: group = images->graze_a; break;
    case ACTION_GRAZE_B: group = images->graze_b; break;
    case ACTION_MELEE: group = images->attack; break;
    case ACTION_FLEE_A:
    case ACTION_FLEE_B: group = images->run; break;
    default: group = images->walk; break;
    }
    w->image_id = c->image_groups[group][0] + get(w, FRAME) * 8 + direction;
}

void pharaoh_walker_ostrich_action(const PharaohHerdAnimalContext *c)
{
    update(c, &ostrich_images, 1);
}

void pharaoh_walker_antelope_action(const PharaohHerdAnimalContext *c)
{
    update(c, &antelope_images, 0);
}
