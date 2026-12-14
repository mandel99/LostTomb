#include "religion/GodEffects.h"

#include <math.h>

#include "monuments/PyramidTileQuery.h"
#include "monuments/PyramidWorkQueries.h"
#include "runtime/FormatUnbounded.h"
#include "walker/WalkerMotionIds.h"
#include "building/BuildingStateIds.h"

enum {
    ActionCreated = 8,
    TutorialPlague = 6,
    PyramidBuilding = 0xb7,
    TerrainWaterA = 0x40000,
    TerrainWaterB = 4
};

_Static_assert(sizeof(GodEffectWalker) == sizeof(WalkerQueryRecord) &&
    sizeof(GodEffectBuilding) == sizeof(BuildingTypeRecord),
    "god effect views cover the shared records");

/* 0x0042FB30: a plague empties the house and marks it sick. */
void HousePlagueClear(GodEffectContext *c, int32_t buildingId)
{
    GodEffectBuilding *b = &c->buildings[buildingId];
    const TutorialCompletionContext *t = c->tutorial;

    CityPopulationChange(c->migration, (int32_t)*c->currentPlayer,
        -(int32_t)b->housePopulation);
    b->housePopulation = 0;
    b->houseIsSick = 1;
    b->plagueState = 2;
    b->plagueFc = 0;
    b->plagueE8 = 0;
    if (*t->advisorOverride == 0 &&
        (int32_t)*t->missionId == t->rules[TutorialPlague].missionThreshold &&
        t->flags[TutorialPlague] == 0) {
        TutorialSetFlag(t, TutorialPlague);
    }
}

/* 0x004B1DF0: patrol around the home building, cycling N/E/S/W by 8 tiles. */
void WalkerPatrolSetTarget(GodEffectContext *c, int32_t walkerId)
{
    GodEffectWalker *w = &c->walkers[walkerId];
    GodEffectBuilding *home = &c->buildings[w->homeBuilding];
    const uint8_t cycle = home->patrolCycle;
    int32_t x = home->x, y = home->y;

    w->native39 = 0x0f;
    w->noDestination = 0;
    w->native49 = 0xff;
    w->native48 = 2;
    home->patrolCycle = (uint8_t)(cycle + 2u);
    if ((uint8_t)(cycle + 2u) > 6) {
        home->patrolCycle = 0;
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
    if (x >= *c->mapWidth) x = *c->mapWidth - 1;
    if (y >= *c->mapHeight) y = *c->mapHeight - 1;
    if (MapRoadExistsWithinDistance(c->roadMap, x, y, 1, 6) != 0) {
        w->destinationX = (int16_t)*c->roadMap->resultX;
        w->destinationY = (int16_t)*c->roadMap->resultY;
        return;
    }
    w->noDestination = 1;
}

/* 0x0042FE90: the native result is the byte in AL. */
uint8_t HousePlagueSpawn(GodEffectContext *c, int32_t buildingId)
{
    uint32_t player;
    int32_t walkerId;

    if (buildingId == 0) {
        return 0;
    }
    HousePlagueClear(c, buildingId);
    player = *c->currentPlayer;
    ++c->cities[player].plagueWalkers;
    walkerId = WalkerCreate(c->walkerCreate, (uint8_t)player, PlaguedCitizen,
        c->buildings[buildingId].x, c->buildings[buildingId].y, WalkerDirectionTop);
    if (walkerId != 0) {
        GodEffectWalker *w = &c->walkers[walkerId];
        w->waitTicks = 500;
        w->homeBuilding = (int16_t)buildingId;
        w->actionState = ActionCreated;
        WalkerPatrolSetTarget(c, walkerId);
    }
    return 1;
}

/* 0x004E7410 (result unused by its caller). */
void FrogSpawn(GodEffectContext *c, int32_t buildingId, int32_t x, int32_t y)
{
    char text[500];
    const int32_t id = WalkerCreate(c->walkerCreate, (uint8_t)*c->currentPlayer,
        Frog, x, y, WalkerDirectionTop);
    GodEffectWalker *w = &c->walkers[id];

    w->actionState = ActionCreated;
    w->targetBuilding = (int16_t)buildingId;
    c->buildings[buildingId].frogWalkerId = (int16_t)id;
    RandomGeneratorAdvance(c->random);
    w->waitTicks = (int16_t)(c->random->values->random1_15Bit % 0x96u);
    w->native64 = 0;
    w->native72 = 6;
    FormatUnbounded(text, "Created frog %d at: %d, %d, headed for building: %d\n",
        id, x, y, buildingId);
    if (c->debugOutput) {
        c->debugOutput(c->debugUserData, text);
    }
}

static int32_t DistanceTo(const GodEffectBuilding *b, int32_t x, int32_t y)
{
    const int32_t dx = b->x - x, dy = b->y - y;
    /* Native: fild of the integer sum, fsqrt, __ftol truncation. */
    return (int32_t)sqrt((double)(dy * dy + dx * dx));
}

/* 0x004E75A0: nearest of two water kinds within the map's larger dimension. */
int32_t FrogFindWater(GodEffectContext *c, int32_t buildingId,
    int32_t *x, int32_t *y)
{
    const GodEffectBuilding *b = &c->buildings[buildingId];
    const int32_t limit = *c->mapWidth < *c->mapHeight ? *c->mapHeight : *c->mapWidth;
    int32_t ax, ay, bx, by;
    int32_t first = limit, second = limit;

    if (MapRingActorSearch(c->ringSearch, b->x, b->y, 0, NULL, TerrainWaterA,
            &ax, &ay, limit, 0) != 0) {
        first = DistanceTo(b, ax, ay);
    }
    if (MapRingActorSearch(c->ringSearch, b->x, b->y, 0, NULL, TerrainWaterB,
            &bx, &by, limit, 0) != 0) {
        second = DistanceTo(b, bx, by);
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
void FrogTrySpawn(GodEffectContext *c, int32_t buildingId)
{
    int32_t x, y;
    RandomGeneratorAdvance(c->random);
    if (c->random->values->random1_15Bit % 100u < 0x32u &&
        FrogFindWater(c, buildingId, &x, &y) != 0) {
        FrogSpawn(c, buildingId, x, y);
    }
}

/* 0x004F5340: 2 below 50 %, 1 below 75 % for the most advanced pyramid. */
int32_t PyramidProgressBand(GodEffectContext *c)
{
    int32_t best = -1, bestId = 0;

    if (*c->pyramidScenario == 0) {
        return 0;
    }
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        const GodEffectBuilding *b = &c->buildings[id];
        if (b->state == BuildingStateInUse && b->type == PyramidBuilding &&
            best < (int32_t)b->pyramidVariant) {
            bestId = id;
            best = b->pyramidVariant;
        }
    }
    if (best >= 0) {
        PyramidProgressReport report;
        PyramidBuildProgressReport(c->pyramidSummary, bestId, &report);
        if (report.percent < 0x32) return 2;
        if (report.percent < 0x4b) return 1;
    }
    return 0;
}

/* 0x004F53D0: the native result is the byte in AL. */
uint8_t PyramidReadyForCompletion(GodEffectContext *c, int32_t buildingId)
{
    const GodEffectBuilding *b = &c->buildings[buildingId];
    uint8_t variant;

    if (b->pyramidWorkPhase > 1) {
        return 0;
    }
    PyramidCollectWorkPieces((const BuildingTypeRecord *)(const void *)c->buildings,
        buildingId, c->pyramidStyle, c->regularPartCounts, c->styleFivePartCounts,
        c->frontierParts, c->frontierCount);
    if (*c->frontierCount != 0) {
        return 0;
    }
    variant = b->pyramidVariant;
    if (PyramidHasComplexTemple((int32_t)c->pyramidStyle,
            c->complexTempleByVariant, variant)) {
        const int32_t tile = (c->variantEntryOffsets[variant] + b->gridOffset) - *c->gridStart;
        PyramidMapSegmentUpdate(c->surface, tile % 0xe4, tile / 0xe4, 3, 0);
        if (*c->segmentBlocked != 0) {
            return 0;
        }
    }
    return 1;
}
