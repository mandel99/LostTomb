#include "scenario/SceneCounts.h"
#include "building/BuildingTypeIds.h"
#include "scenario/SceneIndustry.h"
#include "building/BuildingStateIds.h"
#include <string.h>
#include "walker/WalkerStateIds.h"

_Static_assert(offsetof(BuildingTypeRecord, immigrantWalkerId) == 0x2e &&
    offsetof(BuildingTypeRecord, activeShowCount) == 0xa6 &&
    offsetof(BuildingTypeRecord, templeUpgrade) == 0xa9 &&
    offsetof(BuildingTypeRecord, boatWalkerId) == 0xb4 &&
    offsetof(WalkerQueryRecord, state) == 0x0e &&
    offsetof(WalkerQueryRecord, entertainmentBuildingId) == 0x5e,
    "native count cleanup fields");

/* Literal slots in the two36-DWORD arrays, including native holes. */
static int32_t ServiceSlot(uint16_t kind)
{
    switch (kind) {
    case GrainFarm: return 1; case CattleRanch: return 2; case LettuceFarm: return 3;
    case ChickpeasFarm: return 4; case PomegranatesFarm: return 5; case FigFarm: return 6;
    case HuntingLodge: return 8; case Weaponsmith: return 10; case ClayPit: return 11;
    case Brickworks: return 12; case Potter: return 13; case BarleyFarm: return 14;
    case Brewery: return 15; case FlaxFarm: return 16; case HennaFarm: return 32;
    case Weaver: return 17; case GemstoneMine: return 18; case Jeweler: return 19;
    case WoodCutter: return 20; case GoldMine: return 21; case ReedGatherer: return 22;
    case PapyrusMaker: return 23; case StoneQuarry: return 24; case LimestoneQuarry: return 25;
    case GraniteQuarry: return 26; case ChariotMaker: return 28; case CopperMine: return 29;
    case SandstoneQuarry: return 30; case LampMaker: return 34; case PaintMaker: return 33;
    default: return 0;
    }
}

/* Complete Unit00933 C reuse, native004677C0. Counters have native wrap widths. */
void CityRebuildBuildingCounts(SceneCounts *c)
{
    uint32_t *const total = c->totalBuildings, *const active = c->activeBuildings;
    uint32_t *const serviceTotal = c->serviceTotals;
    uint32_t *const serviceActive = c->serviceActives;
    int32_t owner = *c->currentPlayer;
    ScenarioPlayerRuntime *p = &c->players[owner];
    memset(serviceActive, 0, 36 * sizeof(*serviceActive));
    memset(serviceTotal, 0, 36 * sizeof(*serviceTotal));
    p->nativeValue4488 = 0;
    p->nativeValue4630 = 0;
    memset(p->dockBuildingIds, 0, sizeof(p->dockBuildingIds));
    p->nativeValue001c = 0;
    memset(total, 0, 237 * sizeof(*total));
    memset(active, 0, 237 * sizeof(*active));
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *const b = &c->buildings[id];
        int32_t kind, slot, forceServices = 0, linked;
        owner = *c->currentPlayer;
        p = &c->players[owner];
        if (b->state != BuildingStateInUse && b->state != BuildingStateCreated) continue;
        kind = b->buildingType;
        if (b->houseSize) {
            ++total[kind];
            if (b->housePopulation) ++active[kind];
            continue;
        }
        if (kind == WaterLift || kind == Well || kind == WaterSupply) {
            ++total[kind];
            if (b->farmWaterAccess && (kind == Well || b->numWorkers > 0))
                ++active[kind];
        } else if ((slot = ServiceSlot((uint16_t)kind)) != 0) {
            ++serviceTotal[slot];
            if (b->numWorkers > 0) ++serviceActive[slot];
        } else if (kind == FishingWharf) {
            ++serviceTotal[7];
            if (b->numWorkers > 0) {
                ++p->nativeValue4488;
                if (b->boatWalkerId == 0) ++p->nativeValue4630;
                ++serviceActive[7];
            }
        } else if (kind == Dock || kind == DockUp) {
            const uint32_t dock = total[Dock];
            if ((int32_t)dock < 10) {
                if (b->numWorkers > 0 && b->farmWaterAccess)
                    p->dockBuildingIds[dock] = (int16_t)id;
                total[Dock] = dock + 1;
            }
        } else if ((kind >= TempleComplexOsiris && kind <= TempleComplexBast) ||
                   (kind >= TempleComplexGod5 && kind <= TempleComplexGod9)) {
            if (BuildingFollowLink(c->buildings, id) == id) {
                kind = b->buildingType;
                ++total[kind];
                if (b->numWorkers > 0) ++active[kind];
            }
        } else if (kind >= ShrineOsiris && kind <= ShrineGod9) {
            ++total[kind];
            if (MapHasRoadAccessNearby(c->access, b->x, b->y))
                ++active[b->buildingType];
        } else {
            int32_t root;
            ++total[kind];
            if (kind == Booth) {
                root = BuildingFollowLink(c->buildings, id);
                if (root != id) continue;
                if (c->buildings[root].numWorkers > 0) ++active[31];
                forceServices = 1;
            } else if (kind == Bandstand) {
                root = BuildingFollowLink(c->buildings, id);
                if (root != id) continue;
                root = BuildingFollowLink(c->buildings, id);
                if (c->buildings[root].numWorkers > 0) {
                    ++active[31]; ++active[30];
                }
                forceServices = 1;
            } else if (kind == Pavilion) {
                if (b->numWorkers > 0) {
                    ++active[31]; ++active[30]; ++active[33];
                }
                forceServices = 1;
            } else if (kind == SenetHouse) {
                if (b->numWorkers > 0) ++active[32];
            } else if (kind == Zoo) {
                if (b->numWorkers > 0) ++active[226];
            } else {
                if (kind == Recruiter) p->monumentSiteBuildingId = (uint32_t)id;
                if (b->numWorkers > 0) ++active[kind];
            }
        }
        linked = b->immigrantWalkerId;
        if (linked && (c->walkers[linked].state != WalkerStateAlive ||
            c->walkers[linked].entertainmentBuildingId != id))
            b->immigrantWalkerId = 0;
        if (forceServices ||
            BuildingIsFloodplainFarm(&c->farmQuery, id)) {
            uint8_t count = 0;
            if (b->jugglerShowDays) { --b->jugglerShowDays; ++count; }
            if (b->musicianShowDays) { --b->musicianShowDays; ++count; }
            if (b->templeUpgrade) { --b->templeUpgrade; ++count; }
            b->activeShowCount = count;
        }
    }
}

static bool IsFarm(void *userData, int32_t id)
{
    const SceneCounts *c = userData;
    return (uint8_t)BuildingIsFarm(c->buildings, id) != 0;
}

static bool HasFloodplain(void *userData, int32_t id)
{
    SceneCounts *c = userData;
    const BuildingTypeRecord *b = &c->buildings[id];
    /* Same native894A0->89470->blocking-tile chain, actual city coordinates. */
    return (uint8_t)RegionHasActiveOccupant(c->occupancy,
        b->x, b->y, 3, 3) != 0;
}

static void Counts(void *userData)
{
    SceneCounts *c = userData;
    c->occupancy->gridOrigin = (uint32_t)c->initialize->geometry->gridStart;
    c->occupancy->terrain = c->roads->terrain;
    c->occupancy->lastOrigin = c->roads->scanTile;
    c->access->gridStart = c->initialize->geometry->gridStart;
    c->access->players = (const uint8_t *)(const void *)c->initialize->players;
    c->access->currentPlayer =
        (const uint32_t *)(const void *)c->initialize->currentPlayer;
    CityRebuildBuildingCounts(c);
    c->roads->scanTile = c->occupancy->lastOrigin;
}

static void Roads(void *userData)
{
    SceneCounts *c = userData;
    CityRebuildRoadNetworks(c->roads);
}

void SavedGameBindCountSteps(
    SavedGameInitializeOperations *ops, SceneCounts *c)
{
    c->initialize->operations = ops;
    c->roads->geometry = c->initialize->geometry;
    c->roads->players = c->initialize->players;
    c->roads->currentPlayer = c->initialize->currentPlayer;
    c->access->buildings = c->buildings;
    c->access->terrain = c->roads->terrain;
    c->access->regions = c->roads->regions;
    c->farmQuery.isFarm = IsFarm;
    c->farmQuery.isOnFloodplain = HasFloodplain;
    c->farmQuery.userData = c;
    ops->step[InitBuildingCounts] =
        (SavedGameStepBinding){c, Counts};
    ops->step[InitRoadNetwork] =
        (SavedGameStepBinding){c, Roads};
}
