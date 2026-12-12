/* Recruiter spawns: tower sentries. */
#include "pharaoh/military/recruiter_spawn.h"
#include "pharaoh/building/building_state_ids.h"

enum { TOWER = 0xad, WALKER_TOWER_SENTRY = 0x2a, ACTION_GOING_TO_TOWER = 0x0c };

int32_t pharaoh_recruiter_create_tower_sentry(PharaohRecruiterSpawnContext *c,
    int32_t recruiter_id)
{
    const PharaohBuildingTypeRecord *recruiter = &c->buildings[recruiter_id];

    if (*c->soldiers_available <= 0) {
        return 0;
    }
    for (int32_t id = 1; id < *c->highest_building_id; ++id) {
        PharaohBuildingTypeRecord *tower = &c->buildings[id];
        PharaohWalkerQueryRecord *w;
        int32_t walker_id;

        if (tower->state != BuildingStateInUse || tower->road_network_id != recruiter->road_network_id ||
                tower->building_type != TOWER || tower->num_workers <= 0 ||
                tower->walker_id2 != 0) {
            continue;
        }
        walker_id = pharaoh_walker_create(c->walker_create, recruiter->player,
            WALKER_TOWER_SENTRY, *c->result_x, *c->result_y, 0);
        w = &c->walkers[walker_id];
        w->action_state = ACTION_GOING_TO_TOWER;
        /* The native road query reports through the shared result globals. */
        c->road_access->result_x = *c->result_x;
        c->road_access->result_y = *c->result_y;
        if (pharaoh_map_has_road_access(c->road_access, tower->x, tower->y, tower->size) == 0) {
            w->state = 2;
        }
        *c->result_x = c->road_access->result_x;
        *c->result_y = c->road_access->result_y;
        w->destination_x = (int16_t)*c->result_x;
        w->destination_y = (int16_t)*c->result_y;
        w->building_id = (int16_t)id;
        tower->walker_id2 = (int16_t)walker_id;
        return 1;
    }
    return 0;
}
