/* House criminal and tomb robber spawning (Pharaoh.exe 0x00469B90..0x00469E40). */
#include "pharaoh/population/criminals.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/record_queries.h"

#include <stddef.h>
#include "pharaoh/core/x87_numeric.h"
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

enum {
    THIEF = 0x17, ROBBER = 0x18
};

static PharaohBuildingTypeRecord *building(PharaohCriminalContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

static PharaohWalkerQueryRecord *walker(PharaohCriminalContext *c, int32_t id)
{
    return (PharaohWalkerQueryRecord *)(void *)c->walkers + id;
}

/* house_models views the house model rows from their pottery field (0x0070CDF8). */
static const PharaohHouseModel *house_model(const PharaohCriminalContext *c, int32_t level)
{
    return (const PharaohHouseModel *)(const void *)(c->house_models
        - offsetof(PharaohHouseModel, pottery)) + level;
}

static void reset_crime(PharaohCriminalContext *c, PharaohBuildingTypeRecord *b)
{
    b->native_e4 = house_model(c, b->subtype)->crime_base;
}

static int is_inhabited_house(const PharaohBuildingTypeRecord *b)
{
    return b->state == BuildingStateInUse && b->house_size != 0 &&
        b->house_population != 0;
}

void pharaoh_criminals_update(PharaohCriminalContext *c)
{
    static const double two_percent = 0.0199999995529651641845703125; /* float 0x0056F568 */
    static const double one = 1.0;
    int32_t budget, robbers = 3, id;
    if (++*c->tick < 10)
        return;
    *c->tick = 0;
    budget = pharaoh_x87_i32_multiply_pair(((const PharaohScenarioPlayerRuntime *)(const void *)c->players
        + *c->current_player)->population, &two_percent, &one);
    for (id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *b = building(c, id);
        if (budget == 0)
            return;
        if (!is_inhabited_house(b) || b->native_e4 != 1000)
            continue;
        pharaoh_criminals_spawn(c, id,
            (uint8_t)(pharaoh_criminals_robbers_have_target(c) && robbers != 0));
        --budget;
        reset_crime(c, b);
        if (robbers > 0)
            --robbers;
    }
}

void pharaoh_criminals_spawn_worst(PharaohCriminalContext *c, int32_t count)
{
    int32_t highest = *c->highest_building;
    for (; count > 0; --count) {
        int32_t id = 1, best = 0, best_crime = 0;
        for (; id <= highest; ++id) {
            PharaohBuildingTypeRecord *b = building(c, id);
            int16_t criminal;
            if (!is_inhabited_house(b))
                continue;
            criminal = b->walker_id;
            if (criminal > 0) {
                const PharaohWalkerQueryRecord *w = walker(c, criminal);
                if (w->state != WalkerStateUnused &&
                    (w->type == THIEF || w->type == ROBBER) &&
                    w->building_id == id)
                    continue;
                b->walker_id = 0;
            }
            if (b->native_e4 > best_crime) {
                best_crime = b->native_e4;
                best = id;
            }
        }
        if (best > 0) {
            pharaoh_criminals_spawn(c, best, pharaoh_criminals_robbers_have_target(c));
            highest = *c->highest_building;
            reset_crime(c, building(c, id)); /* native uses the post-scan index */
        }
    }
}

uint8_t pharaoh_criminals_robbers_have_target(PharaohCriminalContext *c)
{
    /* Jump table 0x00469E18 for resources 0..0x1D; 0 = valuable. */
    static const uint8_t ignored[30] = { 0,1,1,1,1,1,1,0,1,0,1,1,0,1,0,1,0,0,0,0,1,1,0,0,0,0,1,0,1,0 };
    const uint8_t kind = (*c->scenario)[4];
    int32_t r;
    c->select_text(c->user, 0x133, *c->robber_warning);
    if (kind == 'A' || kind == 'V') {
        int32_t id;
        for (id = 1; id <= *c->highest_building; ++id) {
            const PharaohBuildingTypeRecord *b = building(c, id);
            const int16_t type = b->building_type;
            if ((type == BuildingMausoleum || type == BuildingSmallRoyalTomb || type == BuildingMediumRoyalTomb || type == BuildingLargeRoyalTomb || type == BuildingGrandRoyalTomb) &&
                b->runtime_value_016 == -1)
                return 1;
        }
    }
    for (r = 0; r < 0x23; ++r)
        if (r <= 0x1d && !ignored[r] && c->resources[r] > 0)
            return 1;
    return 0;
}

static int keeps_walker(PharaohCriminalContext *c, int32_t building_id, int16_t id, uint8_t type)
{
    const PharaohWalkerQueryRecord *w = walker(c, id);
    return w->state != WalkerStateUnused &&
        (w->type == type || w->type == WalkerTypeNone) &&
        w->building_id == building_id;
}

void pharaoh_criminals_spawn(PharaohCriminalContext *c, int32_t building_id, uint8_t robber)
{
    PharaohBuildingTypeRecord *b = building(c, building_id);
    int32_t w;
    if (b->walker_id > 0) {
        if (keeps_walker(c, building_id, b->walker_id, THIEF))
            return;
        b->walker_id = 0;
    }
    if (b->walker_id > 0) {
        if (keeps_walker(c, building_id, b->walker_id, ROBBER))
            return;
        b->walker_id = 0;
    }
    if (!c->road_within(c->user, b->x, b->y,
            b->size, 2))
        return;
    w = c->create_walker(c->user, b->player, robber ? ROBBER : THIEF,
        *c->road_x, *c->road_y, 4);
    if (w == 0)
        return;
    b->walker_id = (int16_t)w;
    walker(c, w)->action_state = CriminalActionLurking; /* also TombRobberActionLurking */
    walker(c, w)->building_id = (int16_t)building_id;
    walker(c, w)->wait_ticks = (int16_t)((b->spawn_wait_random & 0x0f) + 10);
}
