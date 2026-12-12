/* Walker actions of immigrants, emigrants and the homeless. */
#include "pharaoh/walker/migrant_actions_live.h"
#include "pharaoh/population/house_freeze_ids.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/map/surface_queries.h"
#include "pharaoh/walker/cross_country_setup.h"

#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
#include <string.h>
#include "pharaoh/building/building_state_ids.h"

_Static_assert(sizeof(PharaohWalkerTypeProperties) == 56 &&
    offsetof(PharaohWalkerTypeProperties, speed) == 0x20, "native walker properties");
_Static_assert(offsetof(PharaohWalkerQueryRecord, displaced_people) == 0x64 &&
    offsetof(PharaohWalkerQueryRecord, is_ghost) == 0x65 &&
    offsetof(PharaohWalkerQueryRecord, related_building_id_5c) == 0x5c &&
    offsetof(PharaohWalkerQueryRecord, terrain_usage) == 0x72 &&
    offsetof(PharaohWalkerQueryRecord, cart_offset_x) == 0x6c &&
    offsetof(PharaohWalkerQueryRecord, cart_image_id) == 0x180, "native walker fields");
_Static_assert(offsetof(PharaohBuildingTypeRecord, house_population) == 0x1c &&
    offsetof(PharaohBuildingTypeRecord, house_population_room) == 0x1e &&
    offsetof(PharaohBuildingTypeRecord, distance_from_entry) == 0x20 &&
    offsetof(PharaohBuildingTypeRecord, immigrant_walker_id) == 0x2e &&
    offsetof(PharaohBuildingTypeRecord, house_is_merged) == 4, "native house fields");

enum {
    STATE_DEAD = 2,
    GROUP_EMIGRANT_WALK = 41, GROUP_EMIGRANT_CORPSE = 42, /* 0x00F55CFC/0x00F55D04 */
    GROUP_HOMELESS_WALK = 51, GROUP_HOMELESS_CORPSE = 52, /* 0x00F55D4C/0x00F55D54 */
    GROUP_IMMIGRANT_WALK = 53, GROUP_IMMIGRANT_CORPSE = 54, /* 0x00F55D5C/0x00F55D64 */
    GROUP_SWIM = 177, GROUP_DROWN = 178,           /* 0x00F5613C/0x00F56144 */
    GROUP_SINK = 588,                              /* 0x00F56E14 */
    GROUP_SWIM_SWEPT = 705, GROUP_DROWN_SWEPT = 706 /* 0x00F571BC/0x00F571C4 */
};

/* Native 0x005D048C and 0x005DC23C, read from the pinned EXE. */
static const uint8_t corpse_offsets[64] = {
    0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int8_t cart_offsets[8][2] = {
    {13, -7}, {18, -1}, {12, 7}, {0, 11}, {-13, 6}, {-18, -1}, {-13, -7}, {0, -12}};

static PharaohWalkerQueryRecord *current(const PharaohMigrantActionContext *c)
{
    return &c->walkers[*c->current_walker];
}

static int32_t group(const PharaohMigrantActionContext *c, int32_t index)
{
    return c->image_groups[index][0];
}

static int swept(const PharaohMigrantActionContext *c, const PharaohWalkerQueryRecord *w)
{
    return pharaoh_map_sweep_has_passed(*c->sweep_countdown, *c->sweep_start, w->x) != 0;
}

static int in_water(const PharaohMigrantActionContext *c, const PharaohWalkerQueryRecord *w)
{
    return (c->terrain[w->grid_offset] & TerrainFlagWater) != 0 && c->water_tile_byte[w->grid_offset] == 0;
}

static void advance_frame(PharaohWalkerQueryRecord *w)
{
    w->animation_frame = (uint8_t)(w->animation_frame + 1u);
    if (w->animation_frame >= 12) w->animation_frame = 0;
}

static int32_t image_direction(const PharaohMigrantActionContext *c)
{
    int32_t direction = (int32_t)(int8_t)current(c)->direction - *c->view_orientation;
    if (direction < 0) direction += 8;
    *c->image_direction = direction;
    return direction;
}

static void swim_image(const PharaohMigrantActionContext *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    const int32_t base = group(c, swept(c, w) ? GROUP_SWIM_SWEPT : GROUP_SWIM);
    w->image_id = base + (int32_t)(w->animation_frame / 3u) * 8 + *c->image_direction;
    w->cart_image_id = 0;
}

static void drown_image(const PharaohMigrantActionContext *c)
{
    PharaohWalkerQueryRecord *w = current(c);
    if (w->wait_ticks < 33) {
        w->image_id = group(c, swept(c, w) ? GROUP_DROWN_SWEPT : GROUP_DROWN) +
            w->wait_ticks / 3 + *c->image_direction / 8;
    } else {
        int32_t frame = w->wait_ticks - 33;
        if (frame >= 23) frame = 22;
        w->image_id = group(c, GROUP_SINK) + frame;
    }
}

static void corpse_image(const PharaohMigrantActionContext *c, int32_t base)
{
    PharaohWalkerQueryRecord *w = current(c);
    w->image_id = group(c, base) + corpse_offsets[(w->wait_ticks / 2) & 63];
}

static void walk_image(const PharaohMigrantActionContext *c, int32_t base)
{
    PharaohWalkerQueryRecord *w = current(c);
    w->image_id = group(c, base) + (int32_t)w->animation_frame * 8 + *c->image_direction;
}

/* 0x004B4220 towards the walker's destination tile. */
static void cross_country_to_destination(PharaohWalkerQueryRecord *w)
{
    pharaoh_walker_cross_country_setup(w, w->cross_country_x, w->cross_country_y,
        w->destination_x * 15, w->destination_y * 15, 0);
}

static int32_t house_capacity(const PharaohMigrantActionContext *c, int32_t house)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[house];
    const int32_t people = c->house_models[b->subtype].max_people;
    return b->house_is_merged != 0 ? people * 4 : people;
}

static uint8_t plague_flag(const PharaohBuildingTypeRecord *b)
{
    return ((const uint8_t *)b)[0x87];
}

/* Reduce the arriving group to the free room; an empty house becomes a hut. */
static void limit_group(const PharaohMigrantActionContext *c, int32_t house, int32_t capacity)
{
    int32_t room = capacity - c->buildings[house].house_population;
    if (room < 0) room = 0;
    if (room < (int32_t)current(c)->displaced_people)
        current(c)->displaced_people = (uint8_t)room;
}

static int32_t join_house(const PharaohMigrantActionContext *c, int32_t house, int32_t capacity)
{
    PharaohBuildingTypeRecord *b = &c->buildings[house];
    const int32_t people = current(c)->displaced_people;
    b->house_population = (int16_t)(uint16_t)((uint16_t)b->house_population + (uint32_t)people);
    b->house_population_room = (int16_t)(uint16_t)((uint32_t)capacity -
        (uint32_t)(uint16_t)b->house_population);
    return people;
}

static uint32_t road_near(const PharaohMigrantActionContext *c, int32_t x, int32_t y,
    uint32_t size, int32_t distance)
{
    return pharaoh_map_road_exists_within_distance(c->road, x, y, size, distance);
}

static void set_road_destination(const PharaohMigrantActionContext *c, PharaohWalkerQueryRecord *w)
{
    w->destination_x = (int16_t)*c->road->result_x;
    w->destination_y = (int16_t)*c->road->result_y;
}

static const PharaohScenarioPlayerRuntime *player(const PharaohMigrantActionContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

void pharaoh_walker_immigrant_action(const PharaohMigrantActionContext *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = c->properties[w->type].speed;
    const int32_t home = w->related_building_id_5c;
    PharaohBuildingTypeRecord *b = &c->buildings[home];
    int water;

    w->terrain_usage = 0;
    w->cart_image_id = 0;
    water = in_water(c, w);
    if (b->state != BuildingStateInUse || b->immigrant_walker_id != id || b->house_size == 0) {
        w->state = STATE_DEAD;
        return;
    }
    advance_frame(w);
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user, id);
        break;
    case WalkerActionDying:
        pharaoh_walker_wait_tick(c->walkers, id);
        break;
    case MigrantActionStart:
        w->is_ghost = 1;
        w->animation_frame = 0;
        w->wait_ticks = (int16_t)(w->wait_ticks - 1);
        if (w->wait_ticks > 0) break;
        if (road_near(c, b->x, b->y, b->size, 2) == 0) {
            w->state = STATE_DEAD;
        } else {
            w->action_state = MigrantActionWalking;
            set_road_destination(c, w);
            w->roam_length = 0;
        }
        break;
    case MigrantActionWalking:
        w->is_ghost = 0;
        pharaoh_walker_speed_schedule_live(c->speed, id, (uint32_t)speed);
        if (w->direction == WalkerDirectionReroute) {
            w->action_state = MigrantActionStart;
            w->wait_ticks = 1;
            pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, id);
        } else if (w->direction == WalkerDirectionLost) {
            b->immigrant_walker_id = 0;
            b->distance_from_entry = 0;
            w->state = STATE_DEAD;
        } else if (w->direction == WalkerDirectionArrived) {
            w->action_state = MigrantActionEntering;
            w->destination_x = b->x;
            w->destination_y = b->y;
            cross_country_to_destination(w);
            w->roam_length = 0;
        }
        break;
    case MigrantActionEntering:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (pharaoh_walker_cross_country_advance(c->motion, id, 1) == 1) {
            const int32_t capacity = house_capacity(c, home);
            w->state = STATE_DEAD;
            limit_group(c, home, capacity);
            if (b->house_population == 0 && *c->houses_frozen == HousesThawed)
                c->house_type(c->user, home, 10);
            if (plague_flag(b) == 0)
                c->population_change(c->user, (int32_t)*c->current_player,
                    join_house(c, home, capacity));
            b->immigrant_walker_id = 0;
        }
        w->is_ghost = (uint8_t)(w->cross_country_terrain_timer != 0);
        break;
    default:
        w->action_state = MigrantActionStart;
        break;
    }
    (void)image_direction(c);
    if (w->action_state == WalkerActionDying) {
        if (water) drown_image(c);
        else corpse_image(c, GROUP_IMMIGRANT_CORPSE);
    } else if (water) {
        swim_image(c);
    } else {
        walk_image(c, GROUP_IMMIGRANT_WALK);
        w->cart_image_id = 0;
    }
}

void pharaoh_walker_emigrant_action(const PharaohMigrantActionContext *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = c->properties[w->type].speed;
    int32_t direction;
    int water;

    w->terrain_usage = 0;
    w->cart_image_id = 0;
    water = in_water(c, w);
    advance_frame(w);
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user, id);
        break;
    case WalkerActionDying:
        pharaoh_walker_wait_tick(c->walkers, id);
        break;
    case MigrantActionStart:
        w->is_ghost = 1;
        w->animation_frame = 0;
        w->wait_ticks = (int16_t)(w->wait_ticks + 1);
        if (w->wait_ticks < 5) break;
        /* Without a road the native walker dies but still sets up its way. */
        if (road_near(c, w->x, w->y, 1, 5) == 0) w->state = STATE_DEAD;
        w->action_state = MigrantActionWalking;
        set_road_destination(c, w);
        cross_country_to_destination(w);
        w->roam_length = 0;
        break;
    case MigrantActionWalking:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (pharaoh_walker_cross_country_advance(c->motion, id, 1) == 1) {
            const int16_t point[2] = {
                player(c)->kingdom_entry_x, player(c)->kingdom_entry_y
            };
            w->action_state = MigrantActionEntering;
            w->destination_x = point[0];
            w->destination_y = point[1];
            w->roam_length = 0;
            w->progress_on_tile = 15;
        }
        w->is_ghost = (uint8_t)(w->cross_country_terrain_timer != 0);
        break;
    case MigrantActionEntering:
        w->use_cross_country = 0;
        w->is_ghost = 0;
        pharaoh_walker_speed_schedule_live(c->speed, id, (uint32_t)speed);
        if (w->direction == WalkerDirectionArrived || w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->state = STATE_DEAD;
        break;
    default:
        w->action_state = MigrantActionStart;
        break;
    }
    direction = image_direction(c);
    if (w->action_state == WalkerActionDying) {
        if (water) {
            drown_image(c);
            w->cart_image_id = 0;
        } else {
            corpse_image(c, GROUP_EMIGRANT_CORPSE);
        }
    } else if (water) {
        swim_image(c);
    } else {
        walk_image(c, GROUP_EMIGRANT_WALK);
    }
    if (w->action_state == MigrantActionEntering) {
        direction += 4;
        if (direction >= 8) direction -= 8;
        *c->cart_direction = direction;
        w->cart_offset_x = cart_offsets[direction][0];
        w->cart_offset_y = cart_offsets[direction][1];
    }
}

/* Claim the house for the homeless walker and head for its road. */
static void go_to_house(const PharaohMigrantActionContext *c, int32_t id, int32_t house)
{
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    c->buildings[house].immigrant_walker_id = (int16_t)id;
    w->related_building_id_5c = (int16_t)house;
    w->action_state = MigrantActionWalking;
    set_road_destination(c, w);
    w->roam_length = 0;
}

static uint32_t house_road(const PharaohMigrantActionContext *c, int32_t house)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[house];
    return road_near(c, b->x, b->y, b->size, 2);
}

static void homeless_enter(const PharaohMigrantActionContext *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const int32_t house = w->related_building_id_5c;
    PharaohBuildingTypeRecord *b = &c->buildings[house];
    int32_t capacity;

    w->state = STATE_DEAD;
    if (house == 0 || b->building_type < BuildingHouseCrudeHut || b->building_type > BuildingHousePalatialEstate || plague_flag(b) != 0) return;
    capacity = house_capacity(c, house);
    limit_group(c, house, capacity);
    if (b->house_population == 0) c->house_type(c->user, house, 10);
    c->add_displaced(c->user, (int32_t)*c->current_player, join_house(c, house, capacity));
    b->immigrant_walker_id = 0;
}

void pharaoh_walker_homeless_action(const PharaohMigrantActionContext *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = c->properties[w->type].speed;
    const int water = in_water(c, w);
    int32_t house;

    advance_frame(w);
    w->terrain_usage = 3;
    switch (w->action_state) {
    case WalkerActionFighting:
        c->melee(c->user, id);
        break;
    case WalkerActionDying:
        pharaoh_walker_wait_tick(c->walkers, id);
        break;
    case MigrantActionStart:
        w->animation_frame = 0;
        w->wait_ticks = (int16_t)(w->wait_ticks + 1);
        if (w->wait_ticks <= 51) break;
        house = pharaoh_house_population_closest_with_room(c->buildings, *c->highest_building,
            w->x, w->y, c->distance_x, c->distance_y);
        if (house == 0) {
            const int16_t point[2] = {
                player(c)->kingdom_exit_x, player(c)->kingdom_exit_y
            };
            w->action_state = MigrantActionLeaving;
            w->destination_x = point[0];
            w->destination_y = point[1];
            w->roam_length = 0;
            w->wait_ticks = 0;
        } else if (house_road(c, house) == 0) {
            w->state = STATE_DEAD;
        } else {
            go_to_house(c, id, house);
        }
        break;
    case MigrantActionWalking:
        w->is_ghost = 0;
        pharaoh_walker_speed_schedule_live(c->speed, id, (uint32_t)speed);
        house = w->related_building_id_5c;
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) {
            w->state = STATE_DEAD;
            c->buildings[house].immigrant_walker_id = 0;
        } else if (w->direction == WalkerDirectionArrived) {
            w->action_state = MigrantActionEntering;
            w->destination_x = c->buildings[house].x;
            w->destination_y = c->buildings[house].y;
            cross_country_to_destination(w);
            w->roam_length = 0;
        }
        break;
    case MigrantActionLeaving:
        pharaoh_walker_speed_schedule_live(c->speed, id, (uint32_t)speed);
        if (w->direction == WalkerDirectionArrived || w->direction == WalkerDirectionLost) w->state = STATE_DEAD;
        else if (w->direction == WalkerDirectionReroute)
            pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, id);
        w->wait_ticks = (int16_t)(w->wait_ticks + 1);
        if (w->wait_ticks > 30) {
            w->wait_ticks = 0;
            house = pharaoh_house_population_closest_with_room(c->buildings, *c->highest_building,
                w->x, w->y, c->distance_x, c->distance_y);
            if (house > 0 && house_road(c, house) != 0) {
                go_to_house(c, id, house);
                pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, id);
            }
        }
        break;
    case MigrantActionEntering:
        w->use_cross_country = 1;
        w->is_ghost = 1;
        if (pharaoh_walker_cross_country_advance(c->motion, id, 1) == 1) homeless_enter(c, id);
        break;
    default:
        w->action_state = MigrantActionStart;
        break;
    }
    (void)image_direction(c);
    if (w->action_state == WalkerActionDying) {
        if (water) {
            drown_image(c);
            w->cart_image_id = 0;
        } else {
            corpse_image(c, GROUP_HOMELESS_CORPSE);
        }
    } else if (water) {
        swim_image(c);
    } else {
        walk_image(c, GROUP_HOMELESS_WALK);
    }
}
