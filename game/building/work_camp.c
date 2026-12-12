/* Work camp walker spawning. */
#include "pharaoh/building/work_camp.h"
#include "pharaoh/walker/walker_action_ids.h"

#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/walker/walker_state_ids.h"

enum {
    WALKER_FLOODPLAIN = 5,
    WALKER_LABORER = 0x55,
    MAX_LABORERS = 4
};

/* 0x00467220: keep one type-5 walker for a non-floodplain-farm building at the
   road-access result tile. Native restores that result after 0x004B1DF0. */
void pharaoh_work_camp_spawn_floodplain_walker(PharaohWorkCampContext *c, int32_t building_id)
{
    const int32_t x = c->road_access->result_x, y = c->road_access->result_y;
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    const int16_t walker_id = b->walker_id2;

    if (pharaoh_building_is_floodplain_farm(c->industry, building_id) != 0 ||
            c->players[*c->current_player].native_24 < 1) {
        return;
    }
    if (walker_id == 0) {
        const int32_t id = pharaoh_walker_create(c->walker_create, b->player, WALKER_FLOODPLAIN, x, y, 0);
        b->walker_id2 = (int16_t)id;
        c->walkers[id].action_state = 1;
        c->walkers[id].building_id = (int16_t)building_id;
        pharaoh_walker_patrol_set_target(c->patrol, id);
        c->road_access->result_x = x;
        c->road_access->result_y = y;
        return;
    }
    if (c->walkers[walker_id].state == WalkerStateUnused) {
        b->walker_id2 = 0;
    }
    if (c->walkers[walker_id].type != WALKER_FLOODPLAIN) {
        b->walker_id2 = 0;
    }
    if (c->walkers[walker_id].building_id != building_id) {
        b->walker_id2 = 0;
    }
}

/* 0x004BED70: spawn laborers at a rate set by the staffing percentage. */
void pharaoh_work_camp_spawn_laborers(PharaohWorkCampContext *c, int32_t building_id)
{
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    int32_t percent, delay_limit, x, y;

    if (b->houses_covered < 1) {
        b->native_c3 = 2;
    }
    if (pharaoh_map_has_road_access(c->road_access, b->x, b->y, b->size) == 0) {
        return;
    }
    if (b->houses_covered < 0x33) {
        pharaoh_work_camp_spawn_floodplain_walker(c, building_id);
    }
    x = c->road_access->result_x;
    y = c->road_access->result_y;
    percent = pharaoh_scale_value_to_percent(b->num_workers, c->models[b->building_type].workers).value;
    if (percent >= 100) {
        delay_limit = 3;
    } else if (percent >= 75) {
        delay_limit = 7;
    } else if (percent >= 50) {
        delay_limit = 15;
    } else if (percent >= 25) {
        delay_limit = 29;
    } else if (percent >= 1) {
        delay_limit = 47;
    } else {
        return;
    }
    if (b->runtime_value_a6 >= MAX_LABORERS) {
        return;
    }
    if (++b->walker_spawn_delay > delay_limit) {
        int32_t id;
        b->walker_spawn_delay = 0;
        id = pharaoh_walker_create(c->walker_create, b->player, WALKER_LABORER, x, y, 0);
        b->walker_id = (int16_t)id;
        ++b->runtime_value_a6;
        c->walkers[id].action_state = LaborerActionIdle;
        c->walkers[id].building_id = (int16_t)building_id;
    }
}
