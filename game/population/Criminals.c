/* House criminal and tomb robber spawning (Pharaoh.exe 0x00469B90..0x00469E40). */
#include "population/Criminals.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"

#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include "core/X87Numeric.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"

enum {
    Thief = 0x17, Robber = 0x18
};

static BuildingTypeRecord *Building(CriminalContext *c, int32_t id)
{
    return (BuildingTypeRecord *)(void *)c->buildings + id;
}

static WalkerQueryRecord *Walker(CriminalContext *c, int32_t id)
{
    return (WalkerQueryRecord *)(void *)c->walkers + id;
}

/* houseModels views the house model rows from their pottery field (0x0070CDF8). */
static const HouseModel *LocalHouseModel(const CriminalContext *c, int32_t level)
{
    return (const HouseModel *)(const void *)(c->houseModels
        - offsetof(HouseModel, pottery)) + level;
}

static void ResetCrime(CriminalContext *c, BuildingTypeRecord *b)
{
    b->houseCrimeRisk = LocalHouseModel(c, b->subtype)->crimeBase;
}

static int IsInhabitedHouse(const BuildingTypeRecord *b)
{
    return b->state == BuildingStateInUse && b->houseSize != 0 &&
        b->housePopulation != 0;
}

void CriminalsUpdate(CriminalContext *c)
{
    static const double twoPercent = 0.0199999995529651641845703125; /* float 0x0056F568 */
    static const double one = 1.0;
    int32_t budget, robbers = 3, id;
    if (++*c->tick < 10)
        return;
    *c->tick = 0;
    budget = X87I32MultiplyPair(((const ScenarioPlayerRuntime *)(const void *)c->players
        + *c->currentPlayer)->population, &twoPercent, &one);
    for (id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *b = Building(c, id);
        if (budget == 0)
            return;
        if (!IsInhabitedHouse(b) || b->houseCrimeRisk != 1000)
            continue;
        CriminalsSpawn(c, id,
            (uint8_t)(CriminalsRobbersHaveTarget(c) && robbers != 0));
        --budget;
        ResetCrime(c, b);
        if (robbers > 0)
            --robbers;
    }
}

void CriminalsSpawnWorst(CriminalContext *c, int32_t count)
{
    int32_t highest = *c->highestBuilding;
    for (; count > 0; --count) {
        int32_t id = 1, best = 0, bestCrime = 0;
        for (; id <= highest; ++id) {
            BuildingTypeRecord *b = Building(c, id);
            int16_t criminal;
            if (!IsInhabitedHouse(b))
                continue;
            criminal = b->walkerId;
            if (criminal > 0) {
                const WalkerQueryRecord *w = Walker(c, criminal);
                if (w->state != WalkerStateUnused &&
                    (w->type == Thief || w->type == Robber) &&
                    w->buildingId == id)
                    continue;
                b->walkerId = 0;
            }
            if (b->houseCrimeRisk > bestCrime) {
                bestCrime = b->houseCrimeRisk;
                best = id;
            }
        }
        if (best > 0) {
            CriminalsSpawn(c, best, CriminalsRobbersHaveTarget(c));
            highest = *c->highestBuilding;
            ResetCrime(c, Building(c, id)); /* native uses the post-scan index */
        }
    }
}

uint8_t CriminalsRobbersHaveTarget(CriminalContext *c)
{
    /* Jump table 0x00469E18 for resources 0..0x1D; 0 = valuable. */
    static const uint8_t ignored[30] = { 0,1,1,1,1,1,1,0,1,0,1,1,0,1,0,1,0,0,0,0,1,1,0,0,0,0,1,0,1,0 };
    const uint8_t kind = (*c->scenario)[4];
    int32_t r;
    c->selectText(c->user, 0x133, *c->robberWarning);
    if (kind == 'A' || kind == 'V') {
        int32_t id;
        for (id = 1; id <= *c->highestBuilding; ++id) {
            const BuildingTypeRecord *b = Building(c, id);
            const int16_t type = b->buildingType;
            if ((type == Mausoleum || type == SmallRoyalTomb || type == MediumRoyalTomb || type == LargeRoyalTomb || type == GrandRoyalTomb) &&
                b->serialNumber == -1)
                return 1;
        }
    }
    for (r = 0; r < 0x23; ++r)
        if (r <= 0x1d && !ignored[r] && c->resources[r] > 0)
            return 1;
    return 0;
}

static int KeepsWalker(CriminalContext *c, int32_t buildingId, int16_t id, uint8_t type)
{
    const WalkerQueryRecord *w = Walker(c, id);
    return w->state != WalkerStateUnused &&
        (w->type == type || w->type == WalkerNone) &&
        w->buildingId == buildingId;
}

void CriminalsSpawn(CriminalContext *c, int32_t buildingId, uint8_t robber)
{
    BuildingTypeRecord *b = Building(c, buildingId);
    int32_t w;
    if (b->walkerId > 0) {
        if (KeepsWalker(c, buildingId, b->walkerId, Thief))
            return;
        b->walkerId = 0;
    }
    if (b->walkerId > 0) {
        if (KeepsWalker(c, buildingId, b->walkerId, Robber))
            return;
        b->walkerId = 0;
    }
    if (!c->roadWithin(c->user, b->x, b->y,
            b->size, 2))
        return;
    w = c->createWalker(c->user, b->player, robber ? Robber : Thief,
        *c->roadX, *c->roadY, WalkerDirectionBottom);
    if (w == 0)
        return;
    b->walkerId = (int16_t)w;
    Walker(c, w)->actionState = CriminalActionLurking; /* also TombRobberActionLurking */
    Walker(c, w)->buildingId = (int16_t)buildingId;
    Walker(c, w)->waitTicks = (int16_t)((b->spawnWaitRandom & 0x0f) + 10);
}
