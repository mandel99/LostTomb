#include "walker/CarpenterLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,runtimeValueA6)==0xa6 && offsetof(WalkerQueryRecord,transportState154)==0x154 &&
    offsetof(WalkerQueryRecord,destinationGridOffset)==0x28, "carpenter fields");

enum { CarpenterFrames = 12, MaxRoam = 0x200, GhostTicks = 10,
    TaskWaitBase = 30, TaskWaitSpread = 30, FerryWaitTicks = 100,
    MausoleumRest = 10, AbuSimbelRetries = 4, RampMode = 1,
    GuildType = 0xb1, PyramidType = 0xb7, ObeliskType = 0xcf, ObeliskType2 = 0xd0, SphinxType = 0xd2,
    SunTempleType = 0xd5, MausoleumType = 0xde, LibraryType = 0xe1, CaesareumType = 0xe3,
    LighthouseType = 0xe4, AbuSimbelType = 0xe6,
    RoamTerrainUsage = 1, WalkTerrainUsage = 3, SiteTerrainUsage = 7, HomeRoadRadius = 2,
    Arrived = 8, Blocked = 9, Lost = 10,  };

static WalkerQueryRecord *CurrentCarpenter(const CarpenterLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int16_t TileType(const CarpenterLive *c, int32_t tile)
{
    return c->buildings[tile].buildingType;
}

/* The guild counts its carpenters in +0xA6. */
static void LeaveGuild(const CarpenterLive *c, int32_t guild)
{
    --c->buildings[guild].runtimeValueA6;
}

static void CarpenterRoam(const CarpenterLive *c, WalkerQueryRecord *w)
{
    const BuildingTypeRecord *home;
    if (++w->roamLength < w->maxRoamLength) {
        c->roamTicks(c->userData, *c->currentWalker, 1);
        return;
    }
    home = &c->buildings[w->buildingId];
    if (!c->roadWithin(c->userData, home->x, home->y, home->size, HomeRoadRadius)) {
        CurrentCarpenter(c)->actionState = WalkerActionDying;
        c->roamTicks(c->userData, *c->currentWalker, 1);
        return;
    }
    w = CurrentCarpenter(c);
    w->actionState = CarpenterActionReturningToRoute;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    c->removeRoute(c->userData, *c->currentWalker);
    CurrentCarpenter(c)->roamLength = 0;
    c->roamTicks(c->userData, *c->currentWalker, 1);
}

static void CarpenterLookForJob(const CarpenterLive *c, WalkerQueryRecord *w)
{
    if (w->isGhost) {
        if (++w->waitTicks > GhostTicks) w->isGhost = 0;
        return;
    }
    ++w->waitTicks;
    RandomGeneratorAdvance(&c->random);
    if (w->waitTicks > (int32_t)(c->random.values->random1_15Bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->findJob(c->userData, w->x, w->y, *c->currentWalker)) {
            CurrentCarpenter(c)->actionState = CarpenterActionGoingToSite;
            c->removeRoute(c->userData, *c->currentWalker);
            CurrentCarpenter(c)->roamLength = 0;
        }
        w = CurrentCarpenter(c);
        w->waitTicks = 0;
    }
    if (w->actionState == CarpenterActionRoaming) CarpenterRoam(c, w);
    else w->animationFrame = 0;
}

static int32_t IsWalkSite(int16_t type)
{
    return type == SunTempleType || type == CaesareumType || type == LibraryType || type == LighthouseType ||
        type == MausoleumType;
}

static int32_t IsWorkSite(int16_t type)
{
    return type == SphinxType || type == ObeliskType || type == ObeliskType2 || IsWalkSite(type) ||
        type == AbuSimbelType;
}

static void CarpenterGoToSite(const CarpenterLive *c, WalkerQueryRecord *w, int32_t speed)
{
    int32_t tile = c->buildingGrid[w->destinationGridOffset];
    w->isGhost = 0;
    w->terrainUsage = WalkTerrainUsage;
    if (tile && IsWalkSite(TileType(c, tile))) w->terrainUsage = SiteTerrainUsage;
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = CurrentCarpenter(c);
    if (w->direction == Arrived) {
        if (tile && TileType(c, tile) == PyramidType) {
            w->actionState = CarpenterActionOnRamp;
            c->resetTravel(c->userData, *c->currentWalker);
        } else if (tile && IsWorkSite(TileType(c, tile))) {
            w->actionState = CarpenterActionWorking;
            w->waitTicks = 0;
        } else {
            w->actionState = CarpenterActionHeadingHome;
        }
    } else if (w->direction == Lost) {
        w->actionState = CarpenterActionRoaming;
        w->waitTicks = 0;
    } else if (w->direction == Blocked) {
        c->removeRoute(c->userData, *c->currentWalker);
    }
}

static void CarpenterWork(const CarpenterLive *c, WalkerQueryRecord *w)
{
    int32_t tile = c->buildingGrid[w->destinationGridOffset], id = *c->currentWalker;
    const BuildingTypeRecord *home;
    w->isGhost = 0;
    if (tile == 0) {
        w->actionState = CarpenterActionRoaming;
        w->waitTicks = 0;
        return;
    }
    home = &c->buildings[w->buildingId];
    if (home->state != BuildingStateInUse) {
        w->state = WalkerStateDead;
        return;
    }
    switch (TileType(c, tile)) {
    case PyramidType: c->pyramidWork(c->userData, tile, id); break;
    case SphinxType: c->sphinxWork(c->userData, tile, id, CarpenterActionHeadingHome); break;
    case ObeliskType: case ObeliskType2: c->obeliskWork(c->userData, tile, id, CarpenterActionHeadingHome); break;
    case SunTempleType: c->sunTempleWork(c->userData, tile, id, CarpenterActionHeadingHome); break;
    case CaesareumType: c->caesareumWork(c->userData, c->caesareum, tile, id, CarpenterActionHeadingHome); break;
    case LighthouseType: c->lighthouseWork(c->userData, c->lighthouse, tile, id, CarpenterActionHeadingHome); break;
    case LibraryType: c->libraryWork(c->userData, c->library, tile, id, CarpenterActionHeadingHome); break;
    case AbuSimbelType:
        c->abuSimbelWork(c->userData, c->abuSimbel, tile, id, CarpenterActionHeadingHome);
        w = CurrentCarpenter(c);
        if (w->actionState != CarpenterActionHeadingHome) break;
        if (++w->transportState154 >= AbuSimbelRetries) {
            w->transportState154 = 0;
            break;
        }
        c->abuSimbelFind(c->userData, c->abuSimbel, w->x, w->y, *c->currentWalker, 1);
        break;
    case MausoleumType:
        c->mausoleumWork(c->userData, tile, id, CarpenterActionRoaming);
        w = CurrentCarpenter(c);
        if (w->actionState == CarpenterActionRoaming) w->waitTicks = MausoleumRest;
        break;
    default:
        w->actionState = CarpenterActionHeadingHome;
        w->destinationX = home->roadAccessX;
        w->destinationY = home->roadAccessY;
        break;
    }
}

static void CarpenterWalkBack(const CarpenterLive *c, WalkerQueryRecord *w, int32_t speed, int32_t rejoin)
{
    w->isGhost = 0;
    w->terrainUsage = SiteTerrainUsage;
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = CurrentCarpenter(c);
    if (rejoin && w->direction == Arrived) {
        w->actionState = CarpenterActionRoaming;
        w->waitTicks = 0;
        w->isGhost = 1;
        return;
    }
    if (w->direction != Arrived && w->direction != Lost && w->direction != Blocked) return;
    if (w->direction == Blocked) {
        c->removeRoute(c->userData, *c->currentWalker);
        w = CurrentCarpenter(c);
    }
    w->state = WalkerStateDead;
    LeaveGuild(c, w->buildingId);
}

void WalkerCarpenterActionLive(const CarpenterLive *c)
{
    int32_t id = *c->currentWalker, speed, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    BuildingTypeRecord *home;
    if (++w->animationFrame >= CarpenterFrames) w->animationFrame = 0;
    w->terrainUsage = RoamTerrainUsage;
    w->useCrossCountry = 0;
    w->maxRoamLength = MaxRoam;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    home = &c->buildings[w->buildingId];
    if (home->state != BuildingStateInUse || home->buildingType != GuildType) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        w = CurrentCarpenter(c);
        if (w->state == WalkerStateDead) LeaveGuild(c, w->buildingId);
        break;
    case WalkerActionFighting:
        w->isGhost = 0;
        c->melee(c->userData, id);
        break;
    case WalkerActionOnFerry: w->imageId = 0; break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        if (++w->waitTicks > FerryWaitTicks) {
            w->waitTicks = 0;
            if (!(uint8_t)c->queuedForFerry(c->userData, id)) CurrentCarpenter(c)->actionState = CarpenterActionRoaming;
        }
        break;
    case CarpenterActionRoaming: CarpenterLookForJob(c, w); break;
    case CarpenterActionGoingToSite: CarpenterGoToSite(c, w, speed); break;
    case CarpenterActionWorking: CarpenterWork(c, w); break;
    case CarpenterActionHeadingHome: CarpenterWalkBack(c, w, speed, 0); break;
    case CarpenterActionReturningToRoute: CarpenterWalkBack(c, w, speed, 1); break;
    case CarpenterActionOnRamp:
        w->isGhost = 0;
        c->walkOnRamp(c->userData, id, RampMode, CarpenterActionHeadingHome, CarpenterActionWorking);
        break;
    default: break;
    }
    w = CurrentCarpenter(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == WalkerActionDying)
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    else if (w->actionState == CarpenterActionWorking)
        w->imageId = *c->workImage + (w->animationFrame >> 1) * 8 + direction;
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
}

/* Complete C translation of Pharaoh.exe 0x004A7EA0 (walker type 80). States:
   4 corpse, 5 fighting, 6 ferry ghost, 7 ferry wait, 8 roaming, 9 heading
   home, 10 going to the site, 11 waiting at the pyramid, 12 working,
   13 onto the ramp, 14 choosing a piece, 15 travelling with it. */
enum { BrickGuildType = 0xb2, BrickFrames = 12,
    PyramidTerrain = 0x10000000 };

static WalkerQueryRecord *CurrentBricklayer(const BricklayerLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void BricklayerDies(const BricklayerLive *c, WalkerQueryRecord *w)
{
    w->state = WalkerStateDead;
    --c->buildings[w->buildingId].runtimeValueA6;
}

static void BricklayerLookForJob(const BricklayerLive *c, WalkerQueryRecord *w,
    const BuildingTypeRecord *home)
{
    ++w->waitTicks;
    RandomGeneratorAdvance(&c->random);
    if (w->waitTicks > (int32_t)(c->random.values->random1_15Bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->findJob(c->userData, w->x, w->y, *c->currentWalker)) {
            CurrentBricklayer(c)->actionState = BricklayerActionGoingToSite;
            c->removeRoute(c->userData, *c->currentWalker);
            CurrentBricklayer(c)->roamLength = 0;
        }
        w = CurrentBricklayer(c);
        w->waitTicks = 0;
    }
    if (w->actionState != BricklayerActionRoaming) {
        w->animationFrame = 0;
        return;
    }
    if (++w->roamLength >= w->maxRoamLength) {
        if (!c->roadWithin(c->userData, home->x, home->y, home->size, HomeRoadRadius)) {
            CurrentBricklayer(c)->actionState = WalkerActionDying;
            c->roamTicks(c->userData, *c->currentWalker, 1);
            return;
        }
        w = CurrentBricklayer(c);
        w->actionState = BricklayerActionGoingHome;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
        c->removeRoute(c->userData, *c->currentWalker);
        CurrentBricklayer(c)->roamLength = 0;
    }
    c->roamTicks(c->userData, *c->currentWalker, 1);
}

static int32_t PyramidSite(const BricklayerLive *c, const WalkerQueryRecord *w)
{
    return c->buildings[w->laborerSiteId].buildingType == PyramidType &&
        (c->terrain[w->destinationGridOffset] & PyramidTerrain) != 0;
}

static void BricklayerGoToSite(const BricklayerLive *c, WalkerQueryRecord *w, int32_t speed)
{
    w->terrainUsage = WalkTerrainUsage;
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = CurrentBricklayer(c);
    if (w->direction == Arrived) {
        const int32_t tile = c->buildingGrid[w->destinationGridOffset];
        if (tile != 0) {
            const int16_t type = c->buildings[tile].buildingType;
            if (type == PyramidType) {
                w->actionState = BricklayerActionOnRamp;
                c->resetTravel(c->userData, *c->currentWalker);
                return;
            }
            if (type != SphinxType) {
                w->actionState = BricklayerActionGoingHome;
                return;
            }
        } else if (!PyramidSite(c, w)) {
            w->actionState = BricklayerActionGoingHome;
            return;
        }
        w->actionState = BricklayerActionWorking;
        w->waitTicks = 0;
    } else if (w->direction == Lost) {
        w->actionState = BricklayerActionRoaming;
        w->waitTicks = 0;
    } else if (w->direction == Blocked) {
        c->removeRoute(c->userData, *c->currentWalker);
        w = CurrentBricklayer(c);
        w->actionState = BricklayerActionRoaming;
        w->waitTicks = 0;
    }
}

static void BricklayerWork(const BricklayerLive *c, WalkerQueryRecord *w,
    const BuildingTypeRecord *home, int32_t *started)
{
    const int32_t id = *c->currentWalker;
    const int32_t tile = c->buildingGrid[w->destinationGridOffset];
    if (tile == 0) {
        if (PyramidSite(c, w)) {
            c->templeWork(c->userData, w->laborerSiteId, id, BricklayerActionGoingHome);
        } else {
            w->actionState = BricklayerActionRoaming;
            w->waitTicks = 0;
        }
        return;
    }
    if (home->state != BuildingStateInUse) {
        w->state = WalkerStateDead;
        return;
    }
    BuildingTypeRecord *const site = &c->buildings[tile];
    if (site->buildingType == PyramidType) {
        if (site->pyramidWorkPhase == 0) *started = 1;
        c->blockWork(c->userData, tile, id);
    } else if (site->buildingType == SphinxType) {
        c->sphinxWork(c->userData, tile, id, BricklayerActionGoingHome);
    } else {
        --site->monumentRemainingBlocks;
        w->actionState = BricklayerActionGoingHome;
        w->destinationX = home->roadAccessX;
        w->destinationY = home->roadAccessY;
    }
}

/* The waiting animation of state 11 (native jump table 0x004A87EC). It
   returns 0 when the image is left unchanged. */
static int32_t BricklayerWaitImage(const BricklayerLive *c, WalkerQueryRecord *w,
    int32_t direction)
{
    const int32_t step = (w->waitTicks >> 1) + *c->currentWalker * 13;
    switch ((step / 9) & 3) {
    case 0: w->imageId = *c->carryImage + ((step >> 2) & 1) * 8 + direction; return 1;
    case 1: w->imageId = *c->carryImage + (step % 9) * 8 + direction; return 1;
    case 2:
        if ((step & 7) != 4) return 0;
        switch (c->crtRandom(c->userData) & 3) {
        case 0: w->direction = (uint8_t)((w->direction + 1) & 7); break;
        case 1: w->direction = (uint8_t)((w->direction - 1) & 7); break;
        default: break;
        }
        w->imageId = *c->carryImage + *c->imageDirection;
        return 1;
    default: w->imageId = *c->carryImage + direction; return 1;
    }
}

void WalkerBricklayerActionLive(const BricklayerLive *c)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    int32_t started = 0, direction;
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    if (w->waitTicks < 0) w->waitTicks = 0;
    if (++w->animationFrame >= BrickFrames) w->animationFrame = 0;
    w->terrainUsage = RoamTerrainUsage;
    w->useCrossCountry = 0;
    w->maxRoamLength = MaxRoam;
    BuildingTypeRecord *const home = &c->buildings[w->buildingId];
    if (home->state != BuildingStateInUse || home->buildingType != BrickGuildType) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        w = CurrentBricklayer(c);
        if (w->state == WalkerStateDead) BricklayerDies(c, w);
        break;
    case WalkerActionFighting: c->melee(c->userData, id); break;
    case WalkerActionOnFerry: w->imageId = 0; break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        if (++w->waitTicks > FerryWaitTicks) {
            w->waitTicks = 0;
            if (!(uint8_t)c->queuedForFerry(c->userData, id)) CurrentBricklayer(c)->actionState = BricklayerActionRoaming;
        }
        break;
    case BricklayerActionRoaming: BricklayerLookForJob(c, w, home); break;
    case BricklayerActionGoingHome:
        w->terrainUsage = WalkTerrainUsage;
        c->moveTicks(c->userData, id, speed);
        w = CurrentBricklayer(c);
        if (w->direction == Arrived || w->direction == Lost) BricklayerDies(c, w);
        else if (w->direction == Blocked) c->removeRoute(c->userData, *c->currentWalker);
        break;
    case BricklayerActionGoingToSite: BricklayerGoToSite(c, w, speed); break;
    case BricklayerActionWaiting:
        if (w->monumentAction120 == 0) {
            w->actionState = BricklayerActionGoingHome;
            break;
        }
        if (++w->waitTicks < 0) w->waitTicks = 0;
        if (id != c->buildings[w->monumentToBuilding].pyramidWorkerId64) {
            w->actionState = BricklayerActionGoingHome;
            w->monumentAction120 = 0;
        }
        break;
    case BricklayerActionWorking: BricklayerWork(c, w, home, &started); break;
    case BricklayerActionOnRamp: c->walkOnRamp(c->userData, id, 0, BricklayerActionGoingHome, BricklayerActionSelectingPiece); break;
    case BricklayerActionSelectingPiece: c->selectPiece(c->userData, id, 1, BricklayerActionGoingHome, BricklayerActionGoingHome,
        BricklayerActionTravelling); break;
    case BricklayerActionTravelling:
        if (!(uint8_t)c->advanceTravel(c->userData, id, 1)) break;
        c->snapToTarget(c->userData, *c->currentWalker);
        w = CurrentBricklayer(c);
        w->actionState = c->buildings[w->monumentToBuilding].pyramidWorkPhase == 0 ?
            BricklayerActionWaiting : BricklayerActionWorking;
        w->waitTicks = 0;
        break;
    default: break;
    }
    w = CurrentBricklayer(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == WalkerActionDying) {
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    } else if (w->actionState == BricklayerActionWaiting) {
        (void)BricklayerWaitImage(c, w, direction);
    } else if (w->actionState == BricklayerActionWorking) {
        if (started && w->waitTicks < *c->buildDelay) {
            if (w->animationFrame >= 9) w->animationFrame = 0;
            w->imageId = *c->carryImage + w->animationFrame * 8 + direction;
        } else {
            w->imageId = *c->workImage + (w->waitTicks % 23) * 8 + direction;
        }
    } else {
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A8800 (walker type 81). States:
   4 corpse, 5 fighting, 6 ferry ghost, 7 ferry wait, 8 roaming, 9 going to
   the site, 10 waiting at the site, 11 working, 12 heading home, 13 onto the
   ramp, 14 choosing a piece, 15 travelling with it, 16 arriving with it. */
enum { StoneGuildType = 0xb3,
    SmallTombType = 0xe5, MediumTombType = 0xea, LargeTombType = 0xeb,
    GrandTombType = 0xec };

static WalkerQueryRecord *Stonemason(const StonemasonLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void StonemasonDies(const StonemasonLive *c, WalkerQueryRecord *w)
{
    w->state = WalkerStateDead;
    --c->buildings[w->buildingId].runtimeValueA6;
}

static void StonemasonLookForJob(const StonemasonLive *c, WalkerQueryRecord *w,
    const BuildingTypeRecord *home)
{
    ++w->waitTicks;
    RandomGeneratorAdvance(&c->random);
    if (w->waitTicks > (int32_t)(c->random.values->random1_15Bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->findJob(c->userData, w->x, w->y, *c->currentWalker)) {
            Stonemason(c)->actionState = StonemasonActionGoingToSite;
            c->removeRoute(c->userData, *c->currentWalker);
            Stonemason(c)->roamLength = 0;
        }
        w = Stonemason(c);
        w->waitTicks = 0;
    }
    if (w->actionState != StonemasonActionRoaming) {
        w->animationFrame = 0;
        return;
    }
    if (++w->roamLength >= w->maxRoamLength) {
        if (!c->roadWithin(c->userData, home->x, home->y, home->size, HomeRoadRadius)) {
            Stonemason(c)->actionState = WalkerActionDying;
            c->roamTicks(c->userData, *c->currentWalker, 1);
            return;
        }
        w = Stonemason(c);
        w->actionState = StonemasonActionGoingHome;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
        c->removeRoute(c->userData, *c->currentWalker);
        Stonemason(c)->roamLength = 0;
    }
    c->roamTicks(c->userData, *c->currentWalker, 1);
}

static int32_t StonemasonPyramidSite(const StonemasonLive *c, const WalkerQueryRecord *w,
    int32_t gridOffset)
{
    return c->buildings[w->laborerSiteId].buildingType == PyramidType &&
        (c->terrain[gridOffset] & PyramidTerrain) != 0;
}

/* The state a stonemason takes on reaching a monument tile, or 0 when the
   site is a pyramid that needs the ramp. */
static uint8_t StonemasonArrivalState(const BuildingTypeRecord *site)
{
    switch (site->buildingType) {
    case PyramidType: return 0;
    case SphinxType: case ObeliskType: case ObeliskType2: return StonemasonActionWorking;
    case SunTempleType: return site->subtype != 0 ? StonemasonActionWaiting : StonemasonActionWorking;
    case CaesareumType: case LighthouseType: case LibraryType: case MausoleumType: return StonemasonActionWaiting;
    case SmallTombType: case MediumTombType: case LargeTombType: case GrandTombType: case AbuSimbelType:
        return StonemasonActionWorking;
    default: return StonemasonActionGoingHome;
    }
}

static void StonemasonGoToSite(const StonemasonLive *c, WalkerQueryRecord *w, int32_t speed)
{
    const int32_t gridOffset = w->destinationGridOffset;
    const int32_t tile = c->buildingGrid[gridOffset];
    w->terrainUsage = SiteTerrainUsage;
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = Stonemason(c);
    if (w->direction == Arrived) {
        if (tile != 0) {
            const uint8_t state = StonemasonArrivalState(&c->buildings[tile]);
            if (state == 0) {
                w->actionState = StonemasonActionOnRamp;
                c->resetTravel(c->userData, *c->currentWalker);
                return;
            }
            w->actionState = state;
            if (state != StonemasonActionGoingHome) w->waitTicks = 0;
        } else if (c->buildings[w->laborerSiteId].buildingType != PyramidType) {
            w->actionState = StonemasonActionGoingHome;
        } else if ((c->terrain[gridOffset] & PyramidTerrain) != 0) {
            w->actionState = StonemasonActionWorking;
            w->waitTicks = 0;
        } else {
            c->queueSurfaceRefresh(c->userData, w->laborerSiteId);
            c->publishSurfaceQueue(c->userData);
            Stonemason(c)->actionState = StonemasonActionGoingHome;
        }
    } else if (w->direction == Lost || w->direction == Blocked) {
        const BuildingTypeRecord *const site = &c->buildings[w->laborerSiteId];
        if (StonemasonPyramidSite(c, w, gridOffset)) {
            c->detachFromTile(c->userData, *c->currentWalker);
            w = Stonemason(c);
            w->x = w->destinationX;
            w->y = w->destinationY;
            w->gridOffset = w->destinationGridOffset;
            c->attachToTile(c->userData, *c->currentWalker);
            w = Stonemason(c);
            w->actionState = StonemasonActionWorking;
            w->waitTicks = 0;
            return;
        }
        c->removeRoute(c->userData, *c->currentWalker);
        w = Stonemason(c);
        switch (site->buildingType) {
        case LibraryType: case AbuSimbelType: case CaesareumType: case LighthouseType: break;
        default: w->actionState = StonemasonActionRoaming; break;
        }
        w->waitTicks = 0;
    }
}

static void StonemasonWait(const StonemasonLive *c, WalkerQueryRecord *w)
{
    const int32_t id = *c->currentWalker;
    const int32_t tile = c->buildingGrid[w->destinationGridOffset];
    if (++w->waitTicks < 0) w->waitTicks = 0;
    if ((int8_t)w->direction > 7) {
        RandomGeneratorAdvance(&c->random);
        w->direction = (uint8_t)(c->random.values->random1_3Bit & 7);
    }
    const BuildingTypeRecord *const site = &c->buildings[tile];
    switch (site->buildingType) {
    case PyramidType:
        if (w->monumentAction120 == 0) {
            w->actionState = StonemasonActionGoingHome;
        } else if (id != site->pyramidWorkerId64) {
            w->actionState = StonemasonActionGoingHome;
            w->monumentAction120 = 0;
        }
        break;
    case SunTempleType: case SmallTombType: case MediumTombType: case LargeTombType: case GrandTombType:
    case MausoleumType:
        if (id != site->monumentWorkerId) w->actionState = StonemasonActionGoingHome;
        break;
    case CaesareumType: case LighthouseType: case LibraryType:
        if (id != c->buildings[tile - site->subtype].monumentWorkerId) w->actionState = StonemasonActionGoingHome;
        break;
    default:
        c->removeRoute(c->userData, id);
        w = Stonemason(c);
        w->actionState = StonemasonActionRoaming;
        w->waitTicks = 0;
        break;
    }
}

static void StonemasonWork(const StonemasonLive *c, WalkerQueryRecord *w,
    const BuildingTypeRecord *home, int32_t *started)
{
    const int32_t id = *c->currentWalker;
    const int32_t gridOffset = w->destinationGridOffset;
    const int32_t tile = c->buildingGrid[gridOffset];
    if (tile == 0) {
        if (StonemasonPyramidSite(c, w, gridOffset)) {
            c->templeWork(c->userData, w->laborerSiteId, id, StonemasonActionGoingHome);
        } else {
            w->actionState = StonemasonActionRoaming;
            w->waitTicks = 0;
        }
        return;
    }
    BuildingTypeRecord *const site = &c->buildings[tile];
    switch (site->buildingType) {
    case PyramidType:
        if (site->pyramidWorkPhase == 0) *started = 1;
        c->blockWork(c->userData, tile, id);
        break;
    case SphinxType: c->sphinxWork(c->userData, tile, id, StonemasonActionGoingHome); break;
    case ObeliskType: case ObeliskType2: c->obeliskWork(c->userData, tile, id, StonemasonActionGoingHome); break;
    case SunTempleType: c->sunTempleWork(c->userData, tile, id, StonemasonActionGoingHome); break;
    case CaesareumType: c->caesareumWork(c->userData, c->caesareum, tile, id, StonemasonActionGoingHome); break;
    case SmallTombType: c->royalTombWork(c->userData, c->smallTomb, tile, id, StonemasonActionGoingHome); break;
    case MediumTombType: c->royalTombWork(c->userData, c->mediumTomb, tile, id, StonemasonActionGoingHome); break;
    case LargeTombType: c->royalTombWork(c->userData, c->largeTomb, tile, id, StonemasonActionGoingHome); break;
    case GrandTombType: c->royalTombWork(c->userData, c->grandTomb, tile, id, StonemasonActionGoingHome); break;
    case LighthouseType: c->lighthouseWork(c->userData, c->lighthouse, tile, id, StonemasonActionGoingHome); break;
    case LibraryType: c->libraryWork(c->userData, c->library, tile, id, StonemasonActionGoingHome); break;
    case AbuSimbelType: c->abuSimbelWork(c->userData, c->abuSimbel, tile, id, StonemasonActionGoingHome); break;
    case MausoleumType: c->mausoleumWork(c->userData, tile, id, StonemasonActionGoingHome); break;
    default:
        --site->monumentRemainingBlocks;
        w->actionState = StonemasonActionGoingHome;
        w->destinationX = home->roadAccessX;
        w->destinationY = home->roadAccessY;
        break;
    }
}

static void StonemasonGoHome(const StonemasonLive *c, WalkerQueryRecord *w,
    const BuildingTypeRecord *home, int32_t speed)
{
    if (w->destinationX != home->roadAccessX || w->destinationY != home->roadAccessY) {
        w->destinationX = home->roadAccessX;
        w->destinationY = home->roadAccessY;
        c->removeRoute(c->userData, *c->currentWalker);
    }
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = Stonemason(c);
    if (w->direction != Arrived && w->direction != Lost && w->direction != Blocked) return;
    if (w->direction == Blocked) {
        c->removeRoute(c->userData, *c->currentWalker);
        w = Stonemason(c);
    }
    StonemasonDies(c, w);
}

/* The waiting animation of state 10 (native jump table 0x004A9718). */
static void StonemasonWaitImage(const StonemasonLive *c, WalkerQueryRecord *w,
    int32_t direction)
{
    const int32_t step = (w->waitTicks >> 1) + *c->currentWalker * 13;
    switch ((step / 12) & 3) {
    case 0: w->imageId = *c->carryImage + ((step >> 2) & 1) * 8 + direction; break;
    case 1: w->imageId = *c->carryImage + (step % 12) * 8 + direction; break;
    case 2:
        if ((step & 7) != 4) break;
        w = Stonemason(c);
        switch (c->crtRandom(c->userData) & 3) {
        case 0: w->direction = (uint8_t)((w->direction + 1) & 7); break;
        case 1: w->direction = (uint8_t)((w->direction - 1) & 7); break;
        default: break;
        }
        w->imageId = *c->carryImage + *c->imageDirection;
        break;
    default: w->imageId = *c->carryImage + direction; break;
    }
}

void WalkerStonemasonActionLive(const StonemasonLive *c)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    int32_t started = 0, direction;
    if (w->waitTicks < 0) w->waitTicks = 0;
    if (++w->animationFrame >= BrickFrames) w->animationFrame = 0;
    w->terrainUsage = RoamTerrainUsage;
    w->useCrossCountry = 0;
    w->isGhost = 0;
    w->maxRoamLength = MaxRoam;
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    BuildingTypeRecord *const home = &c->buildings[w->buildingId];
    if (home->state != BuildingStateInUse || home->buildingType != StoneGuildType) {
        w->state = WalkerStateDead;
        return;
    }
    if (w->monumentAction120 > 0) {
        const BuildingTypeRecord *const monument = &c->buildings[w->monumentToBuilding];
        if (monument->buildingType != PyramidType || monument->state == 0) {
            w->actionState = StonemasonActionGoingHome;
            w->monumentAction120 = 0;
        }
    }
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        w = Stonemason(c);
        if (w->state == WalkerStateDead) StonemasonDies(c, w);
        break;
    case WalkerActionFighting: c->melee(c->userData, id); break;
    case WalkerActionOnFerry: w->imageId = 0; break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        if (++w->waitTicks > FerryWaitTicks) {
            w->waitTicks = 0;
            if (!(uint8_t)c->queuedForFerry(c->userData, id)) Stonemason(c)->actionState = StonemasonActionRoaming;
        }
        break;
    case StonemasonActionRoaming: StonemasonLookForJob(c, w, home); break;
    case StonemasonActionGoingToSite: StonemasonGoToSite(c, w, speed); break;
    case StonemasonActionWaiting: StonemasonWait(c, w); break;
    case StonemasonActionWorking: StonemasonWork(c, w, home, &started); break;
    case StonemasonActionGoingHome: StonemasonGoHome(c, w, home, speed); break;
    case StonemasonActionOnRamp: c->walkOnRamp(c->userData, id, 0, StonemasonActionGoingHome, StonemasonActionSelectingPiece); break;
    case StonemasonActionSelectingPiece: c->selectPiece(c->userData, id, 1, StonemasonActionGoingHome, StonemasonActionArrivingAtPiece, StonemasonActionTravelling); break;
    case StonemasonActionArrivingAtPiece: c->arrivePart(c->userData, id); break;
    case StonemasonActionTravelling:
        if (!(uint8_t)c->advanceTravel(c->userData, id, 1)) break;
        c->snapToTarget(c->userData, *c->currentWalker);
        w = Stonemason(c);
        w->actionState = c->buildings[w->monumentToBuilding].pyramidWorkPhase != 0 ?
            StonemasonActionWorking : StonemasonActionWaiting;
        w->waitTicks = 0;
        break;
    default: break;
    }
    w = Stonemason(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == WalkerActionDying) {
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    } else if (w->actionState == StonemasonActionWaiting) {
        StonemasonWaitImage(c, w, direction);
    } else if (w->actionState == StonemasonActionWorking) {
        if (started && w->waitTicks < *c->buildDelay) {
            w->imageId = *c->carryImage + w->animationFrame * 8 + direction;
        } else {
            if (w->animationFrame >= 7) w->animationFrame = 0;
            w->imageId = *c->workImage + w->animationFrame * 8 + direction;
        }
    } else {
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
    }
}
