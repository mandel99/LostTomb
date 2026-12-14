#include "walker/LaborerLive.h"
#include "walker/WalkerActionIds.h"
#include "runtime/FormatUnbounded.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,laborerSiteId)==0x5e && offsetof(WalkerQueryRecord,laborerCycle)==0x6b &&
    offsetof(WalkerQueryRecord,slotLinkId)==0x3a && offsetof(WalkerQueryRecord,monumentToBuilding)==0x4e &&
    offsetof(WalkerQueryRecord,monumentToPosition)==0x50 && offsetof(WalkerQueryRecord,destinationPayload074)==0x74 &&
    offsetof(WalkerQueryRecord,carrierStockIndex)==0x7a && offsetof(WalkerQueryRecord,pyramidWalkMode)==0x120 &&
    offsetof(BuildingTypeRecord,pyramidWorkPhase)==0x55 && offsetof(BuildingTypeRecord,royalTombStock)==0x98 &&
    offsetof(BuildingTypeRecord,monumentRemainingBlocks)==0xc8, "laborer fields");

enum {
    LaborerFrames = 12, FightFrames = 0x20, CycleLength = 0x78, MaxRoam = 0x200, MaxCountryRoam = 0xc80,
    FerryWaitTicks = 100, TeamWaitStep = 30, TeamWaitLimit = 120, HaulRetargetTicks = 30, RestTicks = 42,
    StoragePauseTicks = 4, WorkSearchTries = 4, TeamSize = 5, LoadAmount = 400,
    RoyalTombGoods = 34, SledType = 0x56, SledPullerType = 0x60, MasonType = 0x51, BricklayerType = 0x50,
    HaulingWaitPhase = 8, RampMode = 2,
    PyramidType = 0xb7, SunTempleType = 0xd5, MausoleumType = 0xde, LibraryType = 0xe1, CaesareumType = 0xe3,
    LighthouseType = 0xe4, SmallTombType = 0xe5, MediumTombType = 0xea, LargeTombType = 0xeb, GrandTombType = 0xec,
    ArrivedDirection = 8, BlockedDirection = 9, LostDirection = 10, PulledActionBefore = 17,
    RoamTerrainUsage = 1, WalkTerrainUsage = 3, SiteTerrainUsage = 7, HomeRoadRadius = 2,
     };

static WalkerQueryRecord *CurrentLaborer(const LaborerLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int32_t TileAt(const LaborerLive *c, int32_t gridOffset)
{
    return c->buildingGrid[gridOffset];
}

/* The partner chain is valid while the leader still points back at this laborer and
   its destination tile still holds a building. */
static int32_t LeaderTile(const LaborerLive *c, const WalkerQueryRecord *w, int32_t id)
{
    const WalkerQueryRecord *leader;
    if (w->leadingWalkerId == 0) return 0;
    leader = &c->walkers[w->leadingWalkerId];
    if (leader->leadingWalkerId != id) return 0;
    return TileAt(c, leader->destinationGridOffset);
}

static void ReleaseTomb(const LaborerLive *c, int32_t site)
{
    switch (c->buildings[site].buildingType) {
    case SmallTombType: *c->smallTombBusy = 0; break;
    case MediumTombType: *c->mediumTombBusy = 0; break;
    case LargeTombType: *c->largeTombBusy = 0; break;
    case GrandTombType: *c->grandTombBusy = 0; break;
    default: break;
    }
}

static void DeliverToTomb(const LaborerLive *c, int32_t site)
{
    void *tomb;
    uint8_t *busy;
    switch (c->buildings[site].buildingType) {
    case SmallTombType: tomb = c->smallTomb; busy = c->smallTombBusy; break;
    case MediumTombType: tomb = c->mediumTomb; busy = c->mediumTombBusy; break;
    case LargeTombType: tomb = c->largeTomb; busy = c->largeTombBusy; break;
    case GrandTombType: tomb = c->grandTomb; busy = c->grandTombBusy; break;
    default: return;
    }
    *busy = 0;
    c->buildings[site - c->buildings[site].subtype].royalTombStock += LoadAmount;
    c->updateTombParts(c->userData, tomb, site);
}

/* 0x0045B570 reports the part it could not take; a partial load is put back. */
static void WithdrawLoad(const LaborerLive *c, int32_t site)
{
    WalkerQueryRecord *w = CurrentLaborer(c);
    int32_t missing;
    w->destinationPayload074 = 0;
    missing = c->storageWithdraw(c->userData, *c->currentPlayer, site, w->carrierStockIndex, LoadAmount);
    if (missing == LoadAmount) {
        CurrentLaborer(c)->destinationPayload074 = 0;
    } else if (missing == 0) {
        CurrentLaborer(c)->destinationPayload074 = LoadAmount;
    } else {
        c->storageReturn(c->userData, *c->currentPlayer, site, CurrentLaborer(c)->carrierStockIndex, LoadAmount - missing);
        CurrentLaborer(c)->destinationPayload074 = 0;
    }
}

static void GiveUpLoad(const LaborerLive *c, WalkerQueryRecord *w)
{
    w->resourceId = 0;
    w->actionState = LaborerActionIdle;
    c->detachSlot(c->userData, *c->currentWalker);
    CurrentLaborer(c)->animationFrame = 0;
}

static void SpawnSled(const LaborerLive *c, int32_t player, int32_t leader, int clearSource)
{
    WalkerQueryRecord *w = CurrentLaborer(c), *sled;
    int32_t id = c->create(c->userData, player, SledType, w->x, w->y, 0);
    sled = &c->walkers[id];
    sled->actionState = LaborerActionIdle;
    sled->resourceId = CurrentLaborer(c)->carrierStockIndex;
    sled->leadingWalkerId = (int16_t)leader;
    sled->buildingId = 0;
    sled->waitTicks = 0;
    sled->roamLength = 0;
    if (clearSource) {
        sled->sourceX = 0;
        sled->sourceY = 0;
    }
}

/* Five pullers follow each other behind the laborer, alternating sides. */
static int32_t SpawnTeam(const LaborerLive *c, int32_t player)
{
    int32_t leader = *c->currentWalker, side = 0, left;
    for (left = TeamSize; left; --left) {
        WalkerQueryRecord *w = CurrentLaborer(c), *puller;
        int32_t id = c->create(c->userData, player, SledPullerType, w->x, w->y, 0);
        puller = &c->walkers[id];
        puller->actionState = LaborerActionIdle;
        puller->leadingWalkerId = (int16_t)leader;
        puller->buildingId = 0;
        puller->waitTicks = 0;
        puller->roamLength = 0;
        puller->resourceId = (uint8_t)side;
        side = 1 - side;
        leader = id;
    }
    return leader;
}

static void HeadForSite(WalkerQueryRecord *w, const BuildingTypeRecord *site, uint8_t action)
{
    w->destinationX = site->roadAccessX;
    w->actionState = action;
    w->destinationY = site->roadAccessY;
    w->destinationGridOffset = site->gridOffset;
    w->roamLength = 0;
}

static void FinishTeam(const LaborerLive *c)
{
    CurrentLaborer(c)->waitTicks = 0;
    CurrentLaborer(c)->animationFrame = 0;
}

static void LoadPyramidSled(const LaborerLive *c, int32_t id, int32_t tile, int32_t site)
{
    WalkerQueryRecord *w = CurrentLaborer(c);
    int32_t player = c->buildings[tile].player, leader;
    uint8_t atTarget = 0;
    w->actionState = LaborerActionWaitingForTeam;
    w->waitTicks = 0;
    w->laborerSiteId = (int16_t)tile;
    c->setLayoutTarget(c->userData, id, tile);
    w = CurrentLaborer(c);
    if (w->x == w->destinationX && w->y == w->destinationY) {
        atTarget = 1;
    } else {
        c->routeToDestination(c->userData, *c->currentWalker);
        w = CurrentLaborer(c);
        if (w->slotLinkId <= 0) {
            c->storageReturn(c->userData, *c->currentPlayer, site, w->carrierStockIndex, LoadAmount);
            CurrentLaborer(c)->actionState = LaborerActionIdle;
            return;
        }
    }
    leader = SpawnTeam(c, player);
    SpawnSled(c, player, leader, 0);
    if (atTarget) {
        CurrentLaborer(c)->actionState = LaborerActionWaitingForMason;
        c->pairWithMason(c->userData, *c->currentWalker);
        c->resetTravel(c->userData, *c->currentWalker);
    }
    FinishTeam(c);
}

static uint8_t SiteStillActive(const LaborerLive *c, int32_t tile)
{
    switch (c->buildings[tile].buildingType) {
    case PyramidType: return c->pyramidActive(c->userData, tile);
    case SunTempleType: return c->sunTempleActive(c->userData, tile);
    case MausoleumType: return c->mausoleumActive(c->userData, tile);
    case LibraryType: return c->libraryActive(c->userData, tile);
    case CaesareumType: return c->caesareumActive(c->userData, tile);
    case LighthouseType: return c->lighthouseActive(c->userData, tile);
    default: return 1;
    }
}

static void LaborerAtStorage(const LaborerLive *c, WalkerQueryRecord *w, int32_t id,
    const BuildingTypeRecord *home)
{
    int32_t tile, site;
    const BuildingTypeRecord *target;
    uint8_t action;
    w->isGhost = 0;
    w->terrainUsage = WalkTerrainUsage;
    if (w->carrierStockIndex == RoyalTombGoods) {
        WithdrawLoad(c, w->laborerSiteId);
        w = CurrentLaborer(c);
        if (w->destinationPayload074 == 0) {
            GiveUpLoad(c, w);
            return;
        }
        c->detachSlot(c->userData, *c->currentWalker);
        w = CurrentLaborer(c);
        target = &c->buildings[w->relatedBuildingId5c];
        w->actionState = LaborerActionHaulingToTomb;
        w->laborerSiteId = w->relatedBuildingId5c;
        w->destinationX = target->roadAccessX;
        w->destinationY = target->roadAccessY;
        w->destinationGridOffset = target->gridOffset;
        w->leadingWalkerId = 0;
        w->waitTicks = 0;
        w->roamLength = 0;
        SpawnSled(c, home->player, *c->currentWalker, 1);
        CurrentLaborer(c)->animationFrame = 0;
        return;
    }
    tile = LeaderTile(c, w, id);
    if (tile == 0) {
        c->detachSlot(c->userData, id);
        CurrentLaborer(c)->state = WalkerStateDead;
        return;
    }
    if (!SiteStillActive(c, tile)) {
        c->detachSlot(c->userData, *c->currentWalker);
        CurrentLaborer(c)->state = WalkerStateDead;
        return;
    }
    w = CurrentLaborer(c);
    site = w->laborerSiteId;
    if (++w->waitTicks <= StoragePauseTicks) {
        CurrentLaborer(c)->animationFrame = 0;
        return;
    }
    WithdrawLoad(c, site);
    w = CurrentLaborer(c);
    if (w->destinationPayload074 == 0) {
        GiveUpLoad(c, w);
        return;
    }
    c->detachSlot(c->userData, *c->currentWalker);
    w = CurrentLaborer(c);
    tile = TileAt(c, c->walkers[w->leadingWalkerId].destinationGridOffset);
    target = &c->buildings[tile];
    switch (target->buildingType) {
    case PyramidType: LoadPyramidSled(c, *c->currentWalker, tile, site); return;
    case SunTempleType: action = LaborerActionHaulingToSunTemple; break;
    case CaesareumType: action = LaborerActionHaulingToCaesareum; break;
    case LighthouseType: action = LaborerActionHaulingToLighthouse; break;
    case LibraryType: action = LaborerActionHaulingToLibrary; break;
    case MausoleumType: action = LaborerActionHaulingToMausoleum; break;
    default:
        w->actionState = LaborerActionIdle;
        FinishTeam(c);
        return;
    }
    HeadForSite(w, target, action);
    SpawnSled(c, target->player, SpawnTeam(c, target->player), 0);
    FinishTeam(c);
}

static void MoveOnSite(const LaborerLive *c, WalkerQueryRecord *w, int32_t speed)
{
    w->isGhost = 0;
    w->terrainUsage = SiteTerrainUsage;
    c->moveTicks(c->userData, *c->currentWalker, speed);
}

/* Lost or blocked on the way: a blocked laborer drops its route, a lost one idles. */
static void HaulFailed(const LaborerLive *c, WalkerQueryRecord *w)
{
    if (w->direction == BlockedDirection) {
        c->detachSlot(c->userData, *c->currentWalker);
        return;
    }
    if (w->direction == LostDirection) w->actionState = LaborerActionIdle;
}

static void HandBlockToMason(WalkerQueryRecord *w, WalkerQueryRecord *mason)
{
    if (mason->type == MasonType && mason->actionState == StonemasonActionWaiting) {
        mason->actionState = StonemasonActionWorking;
        mason->waitTicks = 0;
    }
    w->actionState = LaborerActionResting;
    w->waitTicks = 0;
}

/* Every mode-th block reaches a waiting mason of the caesareum, lighthouse or library. */
static void HandCountedBlock(const LaborerLive *c, WalkerQueryRecord *w, int32_t *pending, const int32_t *mode)
{
    WalkerQueryRecord *mason = &c->walkers[w->leadingWalkerId];
    if (mason->type == MasonType && mason->actionState == StonemasonActionWaiting) {
        if (++*pending >= *mode) {
            *pending = 0;
            mason->actionState = StonemasonActionWorking;
            mason->waitTicks = 0;
        }
    }
    w->actionState = LaborerActionResting;
    w->waitTicks = 0;
}

static void HaulCounted(const LaborerLive *c, WalkerQueryRecord *w, int32_t speed, int32_t *pending, const int32_t *mode)
{
    MoveOnSite(c, w, speed);
    w = CurrentLaborer(c);
    if (w->direction == ArrivedDirection) HandCountedBlock(c, w, pending, mode);
    else HaulFailed(c, w);
}

/* Returning to a work site: arrival starts the work, blocked or lost laborers idle. */
static void ReturnToWork(const LaborerLive *c, WalkerQueryRecord *w, int32_t speed, uint8_t work)
{
    MoveOnSite(c, w, speed);
    w = CurrentLaborer(c);
    if (w->direction == ArrivedDirection) {
        w->actionState = work;
        w->waitTicks = 0;
    } else if (w->direction == BlockedDirection || w->direction == LostDirection) {
        w->actionState = LaborerActionIdle;
    }
}

typedef void (*LaborerWorkTick)(void *,int32_t,int32_t,int32_t);

static void WorkSite(const LaborerLive *c, WalkerQueryRecord *w, LaborerWorkTick work, LaborerWorkTick find)
{
    int32_t tile;
    w->isGhost = 0;
    tile = TileAt(c, w->destinationGridOffset);
    if (tile == 0) {
        w->actionState = LaborerActionIdle;
        return;
    }
    work(c->userData, tile, *c->currentWalker, LaborerActionIdle);
    w = CurrentLaborer(c);
    if (w->actionState != LaborerActionIdle) return;
    if (++w->transportState154 >= WorkSearchTries) {
        w->transportState154 = 0;
        return;
    }
    find(c->userData, w->x, w->y, *c->currentWalker);
}

static void HaulToPyramid(const LaborerLive *c, WalkerQueryRecord *w, int32_t speed)
{
    int32_t tile, ignoredX, ignoredY;
    MoveOnSite(c, w, speed);
    w = CurrentLaborer(c);
    if (++w->waitTicks > HaulRetargetTicks) {
        w->waitTicks = 0;
        tile = TileAt(c, w->destinationGridOffset);
        if (tile != 0 && c->buildings[tile].buildingType == PyramidType && c->buildings[tile].pyramidWorkPhase > 1 &&
            !c->levelTile(c->userData, tile - c->buildings[tile].subtype, &ignoredX, &ignoredY, 1))
            CurrentLaborer(c)->actionState = LaborerActionIdle;
    }
    w = CurrentLaborer(c);
    if (w->direction == ArrivedDirection) {
        tile = TileAt(c, w->destinationGridOffset);
        if (tile == 0 || c->buildings[tile].buildingType != PyramidType) {
            w->actionState = LaborerActionIdle;
        } else if (c->buildings[tile].pyramidWorkPhase > 1) {
            CurrentLaborer(c)->actionState = c->retarget(c->userData, *c->currentWalker) ? LaborerActionCrossingToLevel : LaborerActionIdle;
        } else {
            w->actionState = LaborerActionWaitingForMason;
            c->pairWithMason(c->userData, *c->currentWalker);
            c->resetTravel(c->userData, *c->currentWalker);
        }
    } else if (w->direction == LostDirection) {
        w->state = WalkerStateDead;
    } else if (w->direction == BlockedDirection) {
        c->detachSlot(c->userData, *c->currentWalker);
    }
}

static void WaitForTeam(const LaborerLive *c, int32_t speed)
{
    WalkerQueryRecord *w;
    if (!c->partnerWorking(c->userData, *c->currentWalker)) return;
    w = CurrentLaborer(c);
    if (w->slotLinkId <= 0) {
        int16_t ticks = ++w->waitTicks;
        if (ticks % TeamWaitStep == 0) {
            if (ticks >= TeamWaitLimit) w->actionState = LaborerActionIdle;
            else c->routeToDestination(c->userData, *c->currentWalker);
        }
    }
    if (!c->routeHasGap(c->userData, *c->currentWalker)) return;
    w = CurrentLaborer(c);
    w->actionState = LaborerActionHaulingToPyramid;
    HaulToPyramid(c, w, speed);
}

static void WaitForMason(const LaborerLive *c, WalkerQueryRecord *w, int32_t id)
{
    int32_t tile, mason, level;
    w->isGhost = 0;
    if (w->leadingWalkerId != 0 &&
        (tile = TileAt(c, c->walkers[w->leadingWalkerId].destinationGridOffset)) != 0 &&
        c->pyramidActive(c->userData, tile)) {
        id = *c->currentWalker;
    } else {
        id = *c->currentWalker;
        level = CurrentLaborer(c)->monumentToBuilding;
        mason = c->waitingMason(c->userData, level, 1);
        if (mason != 0) {
            id = *c->currentWalker;
            c->walkers[id].leadingWalkerId = (int16_t)mason;
            c->walkers[mason].leadingWalkerId = (int16_t)id;
        } else {
            if (c->buildings[level].monumentRemainingBlocks != 0) return;
            id = *c->currentWalker;
            c->walkers[id].actionState = LaborerActionIdle;
            c->walkers[id].pyramidWalkMode = 0;
        }
    }
    c->walkOnRamp(c->userData, id, RampMode, LaborerActionIdle, LaborerActionOnPyramidRamp);
    w = CurrentLaborer(c);
    if (w->actionState == LaborerActionIdle) w->pyramidWalkMode = 0;
}

static void BoardPyramid(const LaborerLive *c, WalkerQueryRecord *w, int32_t id)
{
    int32_t tile;
    w->isGhost = 0;
    tile = TileAt(c, c->walkers[w->leadingWalkerId].gridOffset);
    if (c->buildings[tile].buildingType == PyramidType) {
        c->beginTravel(c->userData, id, tile, w->monumentToPosition, 0);
        CurrentLaborer(c)->actionState = LaborerActionTravellingOnPyramid;
    } else {
        w->actionState = LaborerActionIdle;
        w->pyramidWalkMode = 0;
    }
}

static void TravelOnPyramid(const LaborerLive *c, WalkerQueryRecord *w, int32_t id)
{
    w->isGhost = 0;
    if (c->advanceTravel(c->userData, id, 1)) {
        int32_t partner = CurrentLaborer(c)->leadingWalkerId;
        WalkerQueryRecord *mason = &c->walkers[partner];
        if (mason->type == MasonType && mason->actionState == StonemasonActionWaiting) {
            mason->actionState = StonemasonActionWorking;
            mason->waitTicks = 0;
            c->deliverBlock(c->userData, partner);
        } else if (mason->type == BricklayerType && mason->actionState == BricklayerActionWaiting) {
            mason->actionState = BricklayerActionWorking;
            mason->waitTicks = 0;
            c->deliverBlock(c->userData, partner);
        }
        w = CurrentLaborer(c);
        w->actionState = LaborerActionResting;
        w->waitTicks = 0;
        return;
    }
    HaulFailed(c, CurrentLaborer(c));
}

static void WaitOnLevel(const LaborerLive *c, int32_t id)
{
    WalkerQueryRecord *w;
    if (c->levelWait(c->userData, id)) return;
    if (c->processingBlocked(c->userData)) {
        CurrentLaborer(c)->actionState = LaborerActionIdle;
        return;
    }
    w = CurrentLaborer(c);
    if (++w->transportState154 >= WorkSearchTries) {
        w->actionState = LaborerActionIdle;
        return;
    }
    CurrentLaborer(c)->actionState = c->retarget(c->userData, *c->currentWalker) ? LaborerActionCrossingToLevel : LaborerActionIdle;
}

static void HaulToTomb(const LaborerLive *c, WalkerQueryRecord *w, int32_t speed)
{
    char text[0x1f4];
    w->terrainUsage = SiteTerrainUsage;
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = CurrentLaborer(c);
    FormatUnbounded(text, "Laborer at x,y: %d, %d\n", w->x, w->y);
    c->outputDebug(c->userData, text);
    w = CurrentLaborer(c);
    if (w->direction == ArrivedDirection) {
        DeliverToTomb(c, w->laborerSiteId);
        CurrentLaborer(c)->state = WalkerStateDead;
    } else if (w->direction == BlockedDirection) {
        c->detachSlot(c->userData, *c->currentWalker);
        w = CurrentLaborer(c);
        w->state = WalkerStateDead;
        ReleaseTomb(c, w->laborerSiteId);
    } else if (w->direction == LostDirection) {
        w->state = WalkerStateDead;
        ReleaseTomb(c, w->laborerSiteId);
    }
}

static void GoToStorage(const LaborerLive *c, WalkerQueryRecord *w, int32_t id, int32_t speed)
{
    w->isGhost = 0;
    w->useCrossCountry = 0;
    w->terrainUsage = WalkTerrainUsage;
    if (LeaderTile(c, w, id) == 0) {
        c->detachSlot(c->userData, id);
        CurrentLaborer(c)->state = WalkerStateDead;
        return;
    }
    c->moveTicks(c->userData, id, speed);
    w = CurrentLaborer(c);
    if (w->direction == ArrivedDirection) {
        w->actionState = LaborerActionAtStorage;
    } else if (w->direction == BlockedDirection) {
        c->detachSlot(c->userData, *c->currentWalker);
        w = CurrentLaborer(c);
        w->state = WalkerStateDead;
        ReleaseTomb(c, w->laborerSiteId);
    } else if (w->direction == LostDirection) {
        w->state = WalkerStateDead;
        ReleaseTomb(c, w->laborerSiteId);
    }
}

static void LeaveCamp(const LaborerLive *c, WalkerQueryRecord *w, int32_t id, const BuildingTypeRecord *home)
{
    w->isGhost = 1;
    w->transportState154 = 0;
    w->animationFrame = 0;
    w->laborerCycle = 0;
    w->leadingWalkerId = 0;
    if (--w->waitTicks > 0) return;
    if (!c->roadWithin(c->userData, home->x, home->y, home->size, HomeRoadRadius)) {
        CurrentLaborer(c)->actionState = WalkerActionDying;
        return;
    }
    if (*c->pyramidCountdown >= 1) return;
    id = *c->currentWalker;
    w = &c->walkers[id];
    w->actionState = LaborerActionLeavingCamp;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    c->crossCountrySetup(c->userData, id, w->crossCountryX, w->crossCountryY,
        w->destinationX * 15, w->destinationY * 15, 0);
    CurrentLaborer(c)->roamLength = 0;
}

static void GoToFarm(const LaborerLive *c, WalkerQueryRecord *w, int32_t id, int32_t speed)
{
    if (c->buildings[w->laborerSiteId].state != BuildingStateInUse) {
        c->findWork(c->userData, id);
        return;
    }
    w->terrainUsage = SiteTerrainUsage;
    w->isGhost = 0;
    if (++w->roamLength >= MaxCountryRoam) w->state = WalkerStateDead;
    c->moveTicks(c->userData, id, speed);
    w = CurrentLaborer(c);
    if (w->direction == ArrivedDirection) c->arriveAtFarm(c->userData, *c->currentWalker);
    else if (w->direction == BlockedDirection) c->detachSlot(c->userData, *c->currentWalker);
    else if (w->direction == LostDirection) w->state = WalkerStateDead;
}

static void Roam(const LaborerLive *c, WalkerQueryRecord *w, int32_t id, const BuildingTypeRecord *home)
{
    w->isGhost = 0;
    if (++w->roamLength >= w->maxRoamLength) {
        if (!c->roadWithin(c->userData, home->x, home->y, home->size, HomeRoadRadius)) {
            id = *c->currentWalker;
            c->walkers[id].state = WalkerStateDead;
            c->roamTicks(c->userData, id, 1);
            return;
        }
        id = *c->currentWalker;
        w = &c->walkers[id];
        w->actionState = LaborerActionReturningHome;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
    }
    c->roamTicks(c->userData, id, 1);
}

void WalkerLaborerActionLive(const LaborerLive *c)
{
    int32_t id = *c->currentWalker, speed, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    const BuildingTypeRecord *home;
    w->terrainUsage = RoamTerrainUsage;
    w->useCrossCountry = 0;
    w->maxRoamLength = MaxRoam;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    if (++w->animationFrame >= LaborerFrames) w->animationFrame = 0;
    if (++w->laborerCycle >= CycleLength) w->laborerCycle = 0;
    home = &c->buildings[w->buildingId];
    if (home->state != BuildingStateInUse) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->actionState) {
    case WalkerActionDying:
        ReleaseTomb(c, w->laborerSiteId);
        c->corpseTick(c->userData, id);
        break;
    case WalkerActionFighting:
        c->melee(c->userData, id);
        w = CurrentLaborer(c);
        if (++w->animationFrame >= FightFrames) w->animationFrame = 0;
        break;
    case WalkerActionOnFerry: w->imageId = 0; break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        if (++w->waitTicks > FerryWaitTicks) {
            w->waitTicks = 0;
            if (!c->queuedForFerry(c->userData, id)) CurrentLaborer(c)->actionState = LaborerActionIdle;
        }
        break;
    case LaborerActionIdle: LeaveCamp(c, w, id, home); break;
    case LaborerActionLeavingCamp:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (c->crossCountryAdvance(c->userData, id, 1) == 1) c->findWork(c->userData, *c->currentWalker);
        CurrentLaborer(c)->isGhost = 1;
        break;
    case LaborerActionGoingToFarm: GoToFarm(c, w, id, speed); break;
    case LaborerActionBackToIdle: case LaborerActionBackToIdleAlt: w->actionState = LaborerActionIdle; break;
    case LaborerActionRoaming: Roam(c, w, id, home); break;
    case LaborerActionReturningHome:
        c->moveTicks(c->userData, id, speed);
        w = CurrentLaborer(c);
        if (w->direction == ArrivedDirection || w->direction == BlockedDirection || w->direction == LostDirection)
            w->state = WalkerStateDead;
        break;
    case LaborerActionGoingToStorage: GoToStorage(c, w, id, speed); break;
    case LaborerActionAtStorage: LaborerAtStorage(c, w, id, home); break;
    case LaborerActionHaulingToPyramid: HaulToPyramid(c, w, speed); break;
    case LaborerActionWaitingForMason: WaitForMason(c, w, id); break;
    case LaborerActionOnPyramidRamp: BoardPyramid(c, w, id); break;
    case LaborerActionTravellingOnPyramid: TravelOnPyramid(c, w, id); break;
    case LaborerActionCrossingToLevel:
        w->useCrossCountry = 1;
        w->isGhost = 0;
        if (c->crossCountryAdvance(c->userData, id, 1) == 1) {
            w = CurrentLaborer(c);
            w->actionState = LaborerActionWaitingOnLevel;
            w->waitTicks = 0;
        }
        break;
    case LaborerActionWaitingOnLevel: WaitOnLevel(c, id); break;
    case LaborerActionHaulingToSunTemple:
        MoveOnSite(c, w, speed);
        w = CurrentLaborer(c);
        if (w->direction == ArrivedDirection) HandBlockToMason(w, &c->walkers[w->leadingWalkerId]);
        else HaulFailed(c, w);
        break;
    case LaborerActionHaulingToMausoleum:
        MoveOnSite(c, w, speed);
        w = CurrentLaborer(c);
        if (w->direction == ArrivedDirection) {
            HandBlockToMason(w, &c->walkers[w->leadingWalkerId]);
        } else if (w->direction == BlockedDirection) {
            c->detachSlot(c->userData, *c->currentWalker);
            CurrentLaborer(c)->roamLength = 0;
        } else if (w->direction == LostDirection) {
            w->actionState = LaborerActionIdle;
        }
        break;
    case LaborerActionReturningToSunTemple: ReturnToWork(c, w, speed, LaborerActionWorkingSunTemple); break;
    case LaborerActionWorkingSunTemple: WorkSite(c, w, c->sunTempleWork, c->sunTempleFind); break;
    case LaborerActionReturningToMausoleum: ReturnToWork(c, w, speed, LaborerActionWorkingMausoleum); break;
    case LaborerActionWorkingMausoleum: WorkSite(c, w, c->mausoleumWork, c->mausoleumFind); break;
    case LaborerActionResting:
        if (++w->waitTicks > RestTicks) {
            w->actionState = LaborerActionIdle;
            w->pyramidWalkMode = 0;
            w->waitTicks = 0;
            w->isGhost = 1;
        }
        break;
    case LaborerActionWaitingForTeam: WaitForTeam(c, speed); break;
    case LaborerActionHaulingToLibrary: HaulCounted(c, w, speed, c->libraryPending, c->libraryMode); break;
    case LaborerActionReturningToLibrary:
        MoveOnSite(c, w, speed);
        w = CurrentLaborer(c);
        if (w->direction == ArrivedDirection) {
            w->actionState = LaborerActionWorkingLibrary;
            w->waitTicks = 0;
        } else {
            HaulFailed(c, w);
        }
        break;
    case LaborerActionWorkingLibrary: WorkSite(c, w, c->libraryWork, c->libraryFind); break;
    case LaborerActionHaulingToCaesareum: HaulCounted(c, w, speed, c->caesareumPending, c->caesareumMode); break;
    case LaborerActionHaulingToLighthouse: HaulCounted(c, w, speed, c->lighthousePending, c->lighthouseMode); break;
    case LaborerActionHaulingToTomb: HaulToTomb(c, w, speed); break;
    default:
        w->actionState = LaborerActionIdle;
        break;
    }
    w = CurrentLaborer(c);
    if (w->state == WalkerStateDead) --c->buildings[w->buildingId].runtimeValueA6;
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    switch (w->actionState) {
    case WalkerActionDying:
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
        return;
    case WalkerActionWaitingForFerry:
        w->imageId = (w->actionStateBefore6_7 == PulledActionBefore ? *c->haulImage : *c->walkImage) +
            w->animationFrame * 8 + direction;
        return;
    case LaborerActionHaulingToPyramid: case LaborerActionWaitingForTeam:
        w->imageId = (w->leadingWalkerId != 0 ? *c->haulImage : *c->walkImage) + w->animationFrame * 8 + direction;
        return;
    case LaborerActionOnPyramidRamp: case LaborerActionTravellingOnPyramid: case LaborerActionHaulingToSunTemple: case LaborerActionHaulingToMausoleum:
    case LaborerActionHaulingToLibrary: case LaborerActionHaulingToCaesareum: case LaborerActionHaulingToLighthouse: case LaborerActionHaulingToTomb:
        w->imageId = *c->haulImage + w->animationFrame * 8 + direction;
        return;
    case LaborerActionWaitingOnLevel: case LaborerActionWorkingSunTemple: case LaborerActionWorkingMausoleum: case LaborerActionWorkingLibrary:
        w->imageId = *c->workImage + (w->animationFrame >> 1) * 8 + direction;
        return;
    default:
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
        return;
    }
}
