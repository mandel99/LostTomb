#include "pharaoh/religion/god_effects.h"

#include <math.h>

#include "pharaoh/monuments/pyramid_tile_query.h"
#include "pharaoh/monuments/pyramid_work_queries.h"
#include "pharaoh/runtime/format_unbounded.h"

enum {
    STATE_IN_USE = 1,
    WALKER_PLAGUE_PRIEST = 0x62,
    WALKER_FROG = 0x6a,
    ACTION_CREATED = 8,
    TUTORIAL_PLAGUE = 6,
    PYRAMID_BUILDING = 0xb7,
    TERRAIN_WATER_A = 0x40000,
    TERRAIN_WATER_B = 4
};

_Static_assert(sizeof(PharaohGodEffectWalker) == sizeof(PharaohWalkerQueryRecord) &&
    sizeof(PharaohGodEffectBuilding) == sizeof(PharaohBuildingTypeRecord),
    "god effect views cover the shared records");

/* 0x0042FB30: a plague empties the house and marks it sick. */
void pharaoh_house_plague_clear(PharaohGodEffectContext *c, int32_t building_id)
{
    PharaohGodEffectBuilding *b = &c->buildings[building_id];
    const PharaohTutorialCompletionContext *t = c->tutorial;

    pharaoh_city_population_change(c->migration, (int32_t)*c->current_player,
        -(int32_t)b->house_population);
    b->house_population = 0;
    b->house_is_sick = 1;
    b->plague_state = 2;
    b->plague_fc = 0;
    b->plague_e8 = 0;
    if (*t->advisor_override == 0 &&
        (int32_t)*t->mission_id == t->rules[TUTORIAL_PLAGUE].mission_threshold &&
        t->flags[TUTORIAL_PLAGUE] == 0) {
        pharaoh_tutorial_set_flag(t, TUTORIAL_PLAGUE);
    }
}

/* 0x004B1DF0: patrol around the home building, cycling N/E/S/W by 8 tiles. */
void pharaoh_walker_patrol_set_target(PharaohGodEffectContext *c, int32_t walker_id)
{
    PharaohGodEffectWalker *w = &c->walkers[walker_id];
    PharaohGodEffectBuilding *home = &c->buildings[w->home_building];
    const uint8_t cycle = home->patrol_cycle;
    int32_t x = home->x, y = home->y;

    w->native_39 = 0x0f;
    w->no_destination = 0;
    w->native_49 = 0xff;
    w->native_48 = 2;
    home->patrol_cycle = (uint8_t)(cycle + 2u);
    if ((uint8_t)(cycle + 2u) > 6) {
        home->patrol_cycle = 0;
    }
    if (cycle == 0) {
        y -= 8;
    } else if (cycle == 2) {
        x += 8;
    } else if (cycle == 4) {
        y += 8;
    } else if (cycle == 6) {
        x -= 8;
    }
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= *c->map_width) x = *c->map_width - 1;
    if (y >= *c->map_height) y = *c->map_height - 1;
    if (pharaoh_map_road_exists_within_distance(c->road_map, x, y, 1, 6) != 0) {
        w->destination_x = (int16_t)*c->road_map->result_x;
        w->destination_y = (int16_t)*c->road_map->result_y;
        return;
    }
    w->no_destination = 1;
}

/* 0x0042FE90: the native result is the byte in AL. */
uint8_t pharaoh_house_plague_spawn(PharaohGodEffectContext *c, int32_t building_id)
{
    uint32_t player;
    int32_t walker_id;

    if (building_id == 0) {
        return 0;
    }
    pharaoh_house_plague_clear(c, building_id);
    player = *c->current_player;
    ++c->cities[player].plague_walkers;
    walker_id = pharaoh_walker_create(c->walker_create, (uint8_t)player, WALKER_PLAGUE_PRIEST,
        c->buildings[building_id].x, c->buildings[building_id].y, 0);
    if (walker_id != 0) {
        PharaohGodEffectWalker *w = &c->walkers[walker_id];
        w->wait_ticks = 500;
        w->home_building = (int16_t)building_id;
        w->action_state = ACTION_CREATED;
        pharaoh_walker_patrol_set_target(c, walker_id);
    }
    return 1;
}

/* 0x004E7410 (result unused by its caller). */
void pharaoh_frog_spawn(PharaohGodEffectContext *c, int32_t building_id, int32_t x, int32_t y)
{
    char text[500];
    const int32_t id = pharaoh_walker_create(c->walker_create, (uint8_t)*c->current_player,
        WALKER_FROG, x, y, 0);
    PharaohGodEffectWalker *w = &c->walkers[id];

    w->action_state = ACTION_CREATED;
    w->target_building = (int16_t)building_id;
    c->buildings[building_id].frog_walker_id = (int16_t)id;
    pharaoh_random_generator_advance(c->random);
    w->wait_ticks = (int16_t)(c->random->values->random_1_15_bit % 0x96u);
    w->native_64 = 0;
    w->native_72 = 6;
    pharaoh_format_unbounded(text, "Created frog %d at: %d, %d, headed for building: %d\n",
        id, x, y, building_id);
    if (c->debug_output) {
        c->debug_output(c->debug_user_data, text);
    }
}

static int32_t distance_to(const PharaohGodEffectBuilding *b, int32_t x, int32_t y)
{
    const int32_t dx = b->x - x, dy = b->y - y;
    /* Native: fild of the integer sum, fsqrt, __ftol truncation. */
    return (int32_t)sqrt((double)(dy * dy + dx * dx));
}

/* 0x004E75A0: nearest of two water kinds within the map's larger dimension. */
int32_t pharaoh_frog_find_water(PharaohGodEffectContext *c, int32_t building_id,
    int32_t *x, int32_t *y)
{
    const PharaohGodEffectBuilding *b = &c->buildings[building_id];
    const int32_t limit = *c->map_width < *c->map_height ? *c->map_height : *c->map_width;
    int32_t ax, ay, bx, by;
    int32_t first = limit, second = limit;

    if (pharaoh_map_ring_actor_search(c->ring_search, b->x, b->y, 0, NULL, TERRAIN_WATER_A,
            &ax, &ay, limit, 0) != 0) {
        first = distance_to(b, ax, ay);
    }
    if (pharaoh_map_ring_actor_search(c->ring_search, b->x, b->y, 0, NULL, TERRAIN_WATER_B,
            &bx, &by, limit, 0) != 0) {
        second = distance_to(b, bx, by);
    }
    if (second < first && second < limit) {
        *x = bx;
        *y = by;
        return 1;
    }
    if (first < second && first < limit) {
        *x = ax;
        *y = ay;
        return 1;
    }
    return 0;
}

/* 0x004E7300 (result unused by its caller). */
void pharaoh_frog_try_spawn(PharaohGodEffectContext *c, int32_t building_id)
{
    int32_t x, y;
    pharaoh_random_generator_advance(c->random);
    if (c->random->values->random_1_15_bit % 100u < 0x32u &&
        pharaoh_frog_find_water(c, building_id, &x, &y) != 0) {
        pharaoh_frog_spawn(c, building_id, x, y);
    }
}

/* 0x004F5340: 2 below 50 %, 1 below 75 % for the most advanced pyramid. */
int32_t pharaoh_pyramid_progress_band(PharaohGodEffectContext *c)
{
    int32_t best = -1, best_id = 0;

    if (*c->pyramid_scenario == 0) {
        return 0;
    }
    for (int32_t id = 1; id <= *c->highest_building_id; ++id) {
        const PharaohGodEffectBuilding *b = &c->buildings[id];
        if (b->state == STATE_IN_USE && b->type == PYRAMID_BUILDING &&
            best < (int32_t)b->pyramid_variant) {
            best_id = id;
            best = b->pyramid_variant;
        }
    }
    if (best >= 0) {
        PharaohPyramidProgressReport report;
        pharaoh_pyramid_build_progress_report(c->pyramid_summary, best_id, &report);
        if (report.percent < 0x32) return 2;
        if (report.percent < 0x4b) return 1;
    }
    return 0;
}

/* 0x004F53D0: the native result is the byte in AL. */
uint8_t pharaoh_pyramid_ready_for_completion(PharaohGodEffectContext *c, int32_t building_id)
{
    const PharaohGodEffectBuilding *b = &c->buildings[building_id];
    uint8_t variant;

    if (b->pyramid_work_phase > 1) {
        return 0;
    }
    pharaoh_pyramid_collect_work_pieces((const PharaohBuildingTypeRecord *)(const void *)c->buildings,
        building_id, c->pyramid_style, c->regular_part_counts, c->style_five_part_counts,
        c->frontier_parts, c->frontier_count);
    if (*c->frontier_count != 0) {
        return 0;
    }
    variant = b->pyramid_variant;
    if (pharaoh_pyramid_has_complex_temple((int32_t)c->pyramid_style,
            c->complex_temple_by_variant, variant)) {
        const int32_t tile = (c->variant_entry_offsets[variant] + b->grid_offset) - *c->grid_start;
        pharaoh_pyramid_map_segment_update(c->surface, tile % 0xe4, tile / 0xe4, 3, 0);
        if (*c->segment_blocked != 0) {
            return 0;
        }
    }
    return 1;
}
