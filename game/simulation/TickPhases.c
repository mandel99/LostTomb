/* City simulation tick phase dispatcher. */
#include "ui/WindowIds.h"
#include "simulation/TickPhases.h"
#include "walker/WalkerTypeIds.h"

#include "scenario/PlayerRecord.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include <string.h>
#include "walker/WalkerStateIds.h"

static CityRecord *Player(const TickPhaseContext *c)
{
    return c->players + *c->currentPlayer;
}

static void Step(const TickPhaseOperations *o, TickStep s)
{
    o->step(o->userData, s);
}

static void RunPhase(const TickPhaseContext *c, const TickPhaseOperations *o)
{
    CityRecord *p;

    switch (*c->tick) {
    case 1: o->godsMood(o->userData, 1); break;
    case 2: Step(o, TickStepExportKeep); break;
    case 3: *c->phaseFlag = 1; break;
    case 4: Step(o, TickStepDebtBailout); break;
    case 5: o->armies(o->userData, 0); break;
    case 7: Step(o, TickStepRoadNetworks); break;
    case 8: Step(o, TickStepGranarySupply); break;
    case 9: Step(o, TickStepFlagReset); break;
    case 10: Step(o, TickStepHighestIds); break;
    case 11:
        p = Player(c);
        p->population = 0;
        for (int32_t i = 0; i < 100; ++i) {
            p->population = (int32_t)((uint32_t)p->population + (uint32_t)p->peopleAtAge[i]);
        }
        if (p->highestPopulation < p->population) {
            p->highestPopulation = p->population;
        }
        break;
    case 12: Step(o, TickStepHousesCovered); break;
    case 16: Step(o, TickStepWarehouseStock); break;
    case 17: Step(o, TickStepFood); break;
    case 18: Step(o, TickStepWorkshopStock); break;
    case 19: Step(o, TickStepDockWater); break;
    case 20: Step(o, TickStepProduction); Step(o, TickStepVegetation); break;
    case 21: Step(o, TickStepKingdomAccess); break;
    case 22: Step(o, TickStepHousingCapacity); break;
    case 23: Step(o, TickStepMigration); break;
    case 24: Step(o, TickStepOvercrowding); break;
    case 25:
        Step(o, TickStepLaborDemand);
        Step(o, TickStepUnemployment);
        Step(o, TickStepLaborShares);
        Step(o, TickStepLaborAssign);
        break;
    case 27: Step(o, TickStepWaterLifts); break;
    case 28: Step(o, TickStepWaterAccess); break;
    case 29: o->armies(o->userData, 1); break;
    case 30: *c->phaseFlag = 1; break;
    case 31: Step(o, TickStepWalkerGeneration); break;
    case 32: Step(o, TickStepTraders); Step(o, TickStepMonuments); break;
    case 33: Step(o, TickStepBuildingCounts); Step(o, TickStepServiceCoverage); break;
    case 34: Step(o, TickStepMoneyValues); break;
    case 35: {
        p = Player(c);
        if (p->templeComplexPlaced == 0 ||
                o->buildingGroup(o->userData, p->templeComplexBuildingId) != 4) {
            Step(o, TickStepCultureDecay);
        } else if (Player(c)->templeGodBonus == 0) {
            Step(o, TickStepCultureDecay);
            Player(c)->templeGodBonus = 10;
        } else {
            Player(c)->templeGodBonus = 0;
        }
        break;
    }
    case 36: Step(o, TickStepHouseCulture); break;
    case 37: Step(o, TickStepDesirabilityBuildings); Step(o, TickStepDesirabilityTerrain); break;
    case 38: Step(o, TickStepBuildingDesirability); break;
    case 39: Step(o, TickStepHouseEvolve); break;
    case 40: Step(o, TickStepLifecycle); break;
    case 43: Step(o, TickStepBurningRuins); break;
    case 44: Step(o, TickStepFireDamage); break;
    case 45: Step(o, TickStepCriminals); Step(o, TickStepServiceDecay); break;
    case 47: Step(o, TickStepResetCounters); break;
    case 48: Step(o, TickStepTaxCollectorDecay); break;
    case 49: Step(o, TickStepEntertainment); break;
    default: break;
    }
}

static int CountDown(int32_t *value)
{
    return *value > 0 && --*value == 0;
}

void CityTickPhase(const TickPhaseContext *c, const TickPhaseOperations *o)
{
    RunPhase(c, o);
    for (int32_t i = 0; i < 3; ++i) {
        /* Native 0x00452012: the hailstorm sound only counts in the city. */
        if (i == 2 && *c->currentWindow != WindowCity) {
            break;
        }
        if (CountDown(c->soundCountdowns[i])) {
            o->closeSound(o->userData, 2);
            *c->soundPlaying = 0;
        }
    }
    if (*c->sweepCountdown > 0) {
        if (--*c->sweepCountdown == 0) {
            o->refreshWater(o->userData, 0, 0, *c->mapHeight - 1, *c->mapWidth - 1, 1);
            o->refreshMarshland(o->userData, 0, 0, *c->mapHeight - 1, *c->mapWidth - 1);
            Step(o, TickStepRotatedImages);
            for (int32_t w = 1; w < 2000; ++w) {
                const WalkerRecord *r =
                    c->walkers + w;
                if (r->state != WalkerStateUnused && r->type == FishWalker) {
                    o->attachWalker(o->userData, w);
                }
            }
        } else {
            const int32_t column = (*c->sweepTotal - *c->sweepCountdown) / 2;
            if (column < 0xe4) {
                o->refreshWater(o->userData, 0xe5 - column, 0, 0xe6 - column, *c->mapHeight - 1, 1);
                o->refreshMarshland(o->userData, 0xe5 - column, 0, 0xe6 - column, *c->mapHeight - 1);
                Step(o, TickStepRotatedImages);
            }
        }
        *c->redraw = 1;
    }
    if (CountDown(c->pyramidCountdown)) {
        *c->pyramidActive = 0;
    }
    if (++*c->tick > 0x32) {
        *c->tick = 0;
        Step(o, TickStepDay);
    }
    if (*c->pyramidActive != 0) {
        Step(o, TickStepPyramids);
    }
}
