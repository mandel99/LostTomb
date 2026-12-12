/* City simulation tick phase dispatcher. */
#include "pharaoh/simulation/tick_phases.h"
#include "pharaoh/walker/walker_type_ids.h"

#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/record_queries.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/walker/walker_state_ids.h"

static PharaohScenarioPlayerRuntime *player(const PharaohTickPhaseContext *c)
{
    return (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
}

static void step(const PharaohTickPhaseOperations *o, PharaohTickStep s)
{
    o->step(o->user_data, s);
}

static void run_phase(const PharaohTickPhaseContext *c, const PharaohTickPhaseOperations *o)
{
    PharaohScenarioPlayerRuntime *p;

    switch (*c->tick) {
    case 1: o->gods_mood(o->user_data, 1); break;
    case 2: step(o, TickStepExportKeep); break;
    case 3: *c->phase_flag = 1; break;
    case 4: step(o, TickStepDebtBailout); break;
    case 5: o->armies(o->user_data, 0); break;
    case 7: step(o, TickStepRoadNetworks); break;
    case 8: step(o, TickStepGranarySupply); break;
    case 9: step(o, TickStepFlagReset); break;
    case 10: step(o, TickStepHighestIds); break;
    case 11:
        p = player(c);
        p->population = 0;
        for (int32_t i = 0; i < 100; ++i) {
            p->population = (int32_t)((uint32_t)p->population + (uint32_t)p->people_at_age[i]);
        }
        if (p->highest_population < p->population) {
            p->highest_population = p->population;
        }
        break;
    case 12: step(o, TickStepHousesCovered); break;
    case 16: step(o, TickStepWarehouseStock); break;
    case 17: step(o, TickStepFood); break;
    case 18: step(o, TickStepWorkshopStock); break;
    case 19: step(o, TickStepDockWater); break;
    case 20: step(o, TickStepProduction); step(o, TickStepVegetation); break;
    case 21: step(o, TickStepKingdomAccess); break;
    case 22: step(o, TickStepHousingCapacity); break;
    case 23: step(o, TickStepMigration); break;
    case 24: step(o, TickStepOvercrowding); break;
    case 25:
        step(o, TickStepLaborDemand);
        step(o, TickStepUnemployment);
        step(o, TickStepLaborShares);
        step(o, TickStepLaborAssign);
        break;
    case 27: step(o, TickStepWaterLifts); break;
    case 28: step(o, TickStepWaterAccess); break;
    case 29: o->armies(o->user_data, 1); break;
    case 30: *c->phase_flag = 1; break;
    case 31: step(o, TickStepWalkerGeneration); break;
    case 32: step(o, TickStepTraders); step(o, TickStepMonuments); break;
    case 33: step(o, TickStepBuildingCounts); step(o, TickStepServiceCoverage); break;
    case 34: step(o, TickStepMoneyValues); break;
    case 35: {
        p = player(c);
        if (p->temple_complex_enabled == 0 ||
                o->building_group(o->user_data, p->temple_complex_building_id) != 4) {
            step(o, TickStepCultureDecay);
        } else if (player(c)->temple_god_bonus == 0) {
            step(o, TickStepCultureDecay);
            player(c)->temple_god_bonus = 10;
        } else {
            player(c)->temple_god_bonus = 0;
        }
        break;
    }
    case 36: step(o, TickStepHouseCulture); break;
    case 37: step(o, TickStepDesirabilityBuildings); step(o, TickStepDesirabilityTerrain); break;
    case 38: step(o, TickStepBuildingDesirability); break;
    case 39: step(o, TickStepHouseEvolve); break;
    case 40: step(o, TickStepLifecycle); break;
    case 43: step(o, TickStepBurningRuins); break;
    case 44: step(o, TickStepFireDamage); break;
    case 45: step(o, TickStepCriminals); step(o, TickStepServiceDecay); break;
    case 47: step(o, TickStepResetCounters); break;
    case 48: step(o, TickStepTaxCollectorDecay); break;
    case 49: step(o, TickStepEntertainment); break;
    default: break;
    }
}

static int count_down(int32_t *value)
{
    return *value > 0 && --*value == 0;
}

void pharaoh_city_tick_phase(const PharaohTickPhaseContext *c, const PharaohTickPhaseOperations *o)
{
    run_phase(c, o);
    for (int32_t i = 0; i < 3; ++i) {
        if (i == 2 && *c->last_warning != 1) {
            break;
        }
        if (count_down(c->sound_countdowns[i])) {
            o->close_sound(o->user_data, 2);
            *c->sound_playing = 0;
        }
    }
    if (*c->sweep_countdown > 0) {
        if (--*c->sweep_countdown == 0) {
            o->refresh_water(o->user_data, 0, 0, *c->map_height - 1, *c->map_width - 1, 1);
            o->refresh_marshland(o->user_data, 0, 0, *c->map_height - 1, *c->map_width - 1);
            step(o, TickStepRotatedImages);
            for (int32_t w = 1; w < 2000; ++w) {
                const PharaohWalkerQueryRecord *r =
                    (const PharaohWalkerQueryRecord *)(const void *)c->walkers + w;
                if (r->state != WalkerStateUnused && r->type == WalkerTypeFish) {
                    o->attach_walker(o->user_data, w);
                }
            }
        } else {
            const int32_t column = (*c->sweep_total - *c->sweep_countdown) / 2;
            if (column < 0xe4) {
                o->refresh_water(o->user_data, 0xe5 - column, 0, 0xe6 - column, *c->map_height - 1, 1);
                o->refresh_marshland(o->user_data, 0xe5 - column, 0, 0xe6 - column, *c->map_height - 1);
                step(o, TickStepRotatedImages);
            }
        }
        *c->redraw = 1;
    }
    if (count_down(c->pyramid_countdown)) {
        *c->pyramid_active = 0;
    }
    if (++*c->tick > 0x32) {
        *c->tick = 0;
        step(o, TickStepDay);
    }
    if (*c->pyramid_active != 0) {
        step(o, TickStepPyramids);
    }
}
