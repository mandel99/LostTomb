#include "pharaoh/walker/bird_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/scenario/player_record.h"
#include <string.h>

enum { WalkerDead = 2, HuntingLodge = 115, BuildingInUse = 1,
    FlyGroup = 153, DeathGroup = 154 /* 0x00F5607C, 0x00F56084 */ };

static PharaohWalkerQueryRecord *current(const PharaohBirdLive *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t *frame_limit(PharaohWalkerQueryRecord *w) { return &w->frames_per_image; }
static int32_t *frame_tick(PharaohWalkerQueryRecord *w) { return &w->frame_tick; }
static int32_t *hunter_building(PharaohWalkerQueryRecord *w) { return &w->hunter_building_id; }

static void graze(const PharaohBirdLive *c, PharaohWalkerQueryRecord *w, int32_t herd)
{
    const PharaohArmyFormation *f = (const PharaohArmyFormation *)(const void *)c->formations + herd;
    int16_t x, y;
    int32_t spot;

    if (--w->wait_ticks > 0) return;
    pharaoh_random_generator_advance(&c->random);
    x = f->home_x;
    y = f->home_y;
    spot = c->find_spot(c->user_data, x, y, (int32_t)(c->random.values->random_1_15_bit & 15u), w->x, w->y, 1);
    w = current(c);
    if (spot >= 0 && spot < 16) {
        w->destination_x = (int16_t)(c->spot_offsets[spot][0] + x);
        w->destination_y = (int16_t)(c->spot_offsets[spot][1] + y);
        w->action_state = AnimalActionMovingAlt;
    } else {
        w->wait_ticks = 100;
    }
}

static void fly(const PharaohBirdLive *c, int32_t speed)
{
    PharaohWalkerQueryRecord *w;
    c->move(c->user_data, *c->current_walker, speed);
    w = current(c);
    if (w->direction == WalkerDirectionReroute) {
        c->detach_slot(c->user_data, *c->current_walker);
    } else if (w->direction == WalkerDirectionLost) {
        w->state = WalkerDead;
    } else if (w->direction == WalkerDirectionArrived) {
        pharaoh_random_generator_advance(&c->random);
        w->direction = w->previous_direction;
        w->action_state = AnimalActionResting;
        w->wait_ticks = (int16_t)(c->random.values->random_1_15_bit % 150u + 150u);
    }
}

static void flee(const PharaohBirdLive *c, int32_t speed)
{
    PharaohWalkerQueryRecord *w;
    c->move(c->user_data, *c->current_walker, speed * 2);
    w = current(c);
    if (w->direction == WalkerDirectionReroute) {
        c->detach_slot(c->user_data, *c->current_walker);
    } else if (w->direction == WalkerDirectionLost || w->direction == WalkerDirectionArrived) {
        w->direction = w->previous_direction;
        w->action_state = AnimalActionAlert;
    }
}

void pharaoh_walker_bird_action_live(const PharaohBirdLive *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const PharaohBuildingTypeRecord *lodge;
    int16_t *animals;
    uint16_t count;
    int32_t herd, direction;

    ++*frame_tick(w);
    lodge = &c->buildings[*hunter_building(w)];
    if (lodge->building_type != HuntingLodge || lodge->runtime_value_a6 == 0 ||
        lodge->state != BuildingInUse || lodge->num_workers == 0) *hunter_building(w) = 0;
    if (*frame_tick(w) >= *frame_limit(w)) {
        *frame_tick(w) = 0;
        ++w->animation_frame;
    }
    w->terrain_usage = 5;
    animals = &((PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player)->animal_count;
    count = (uint16_t)*animals;
    ++count;
    *animals = (int16_t)count;
    w->use_cross_country = 0;
    w->is_ghost = 0;
    herd = w->herd_target_id_60;
    if (++w->animation_frame >= 50) w->animation_frame = 0;
    switch (w->action_state) {
    case WalkerActionDying: c->corpse_tick(c->user_data, *c->current_walker); break;
    case WalkerActionFighting: c->melee(c->user_data, *c->current_walker); break;
    case AnimalActionIdle:
    case AnimalActionResting: graze(c, w, herd); break;
    case AnimalActionMoving:
    case AnimalActionMovingAlt: fly(c, speed); break;
    case AnimalActionKilled:
        if (w->wait_ticks == 0) c->die(c->user_data, *c->current_walker);
        w = current(c);
        if (++w->wait_ticks > 500) w->action_state = WalkerActionDying;
        break;
    case AnimalActionAlert:
    case AnimalActionAlertAlt: c->react(c->user_data, *c->current_walker); break;
    case AnimalActionFleeing:
    case AnimalActionFleeingAlt: flee(c, speed); break;
    case AnimalActionHidden:
        if (--w->wait_ticks <= 0) {
            *frame_tick(w) = 0;
            *frame_limit(w) = 8;
            w->action_state = AnimalActionIdle;
        }
        w->image_id = 0;
        return;
    default: w->action_state = AnimalActionIdle; break;
    }
    w = current(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == WalkerActionDying || w->action_state == AnimalActionKilled)
        w->image_id = w->wait_ticks >= 25 ? 0 : c->image_groups[DeathGroup][0] + w->wait_ticks;
    else
        w->image_id = c->image_groups[FlyGroup][0] + w->animation_frame / 2;
}
