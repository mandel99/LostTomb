#include "walker/TombArtisanLive.h"
#include "walker/WalkerActionIds.h"
#include "core/NativeFieldView.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,assignedWalkerCount)==0xa6 &&
    offsetof(WalkerQueryRecord,destinationGridOffset)==0x28 && offsetof(WalkerQueryRecord,maxRoamLength)==0x42,
    "tomb artisan fields");

enum { ArtisanFrames = 12, MaxRoam = 0x200, GhostTicks = 10,
    TaskWaitBase = 30, TaskWaitSpread = 30, FerryWaitTicks = 100,
    GuildType = 0xe7, SmallTombType = 0xe5, MediumTombType = 0xea, LargeTombType = 0xeb, GrandTombType = 0xec,
    RoamTerrainUsage = 1, WalkTerrainUsage = 3,  HomeRoadRadius = 2,
    Arrived = 8, Blocked = 9, Lost = 10,  };

static WalkerQueryRecord *Artisan(const TombArtisanLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int32_t IsRoyalTomb(const TombArtisanLive *c, int32_t buildingId)
{
    int16_t type;
    if (buildingId == 0) return 0;
    type = c->buildings[buildingId].buildingType;
    return type == SmallTombType || type == MediumTombType || type == LargeTombType || type == GrandTombType;
}

/* The guild counts its artisans in +0xA6. */
static void LeaveGuild(const TombArtisanLive *c, int32_t guild)
{
    --c->buildings[guild].assignedWalkerCount;
}

static void ArtisanRoam(const TombArtisanLive *c, WalkerQueryRecord *w)
{
    const BuildingTypeRecord *home;
    if (++w->roamLength < w->maxRoamLength) {
        c->roamTicks(c->userData, *c->currentWalker, 1);
        return;
    }
    home = &c->buildings[w->buildingId];
    if (!c->roadWithin(c->userData, home->x, home->y, home->size, HomeRoadRadius)) {
        w->actionState = WalkerActionDying;
        c->roamTicks(c->userData, *c->currentWalker, 1);
        return;
    }
    w = Artisan(c);
    w->actionState = TombArtisanActionReturning;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    c->removeRoute(c->userData, *c->currentWalker);
    Artisan(c)->roamLength = 0;
    c->roamTicks(c->userData, *c->currentWalker, 1);
}

static void ArtisanLookForTask(const TombArtisanLive *c, WalkerQueryRecord *w)
{
    int32_t id = *c->currentWalker;
    if (w->isGhost) {
        if (++w->waitTicks > GhostTicks) w->isGhost = 0;
        return;
    }
    ++w->waitTicks;
    RandomGeneratorAdvance(&c->random);
    if (w->waitTicks > (int32_t)(c->random.values->random1_15Bit % TaskWaitSpread) + TaskWaitBase) {
        if (c->findPaintTask(c->userData, w->x, w->y, id) ||
            (w = Artisan(c), c->findLampTask(c->userData, w->x, w->y, *c->currentWalker))) {
            Artisan(c)->actionState = TombArtisanActionGoingToTomb;
            c->removeRoute(c->userData, *c->currentWalker);
            Artisan(c)->roamLength = 0;
        }
        w = Artisan(c);
        w->waitTicks = 0;
    }
    if (w->actionState == TombArtisanActionRoaming) ArtisanRoam(c, w);
    else w->animationFrame = 0;
}

static void ArtisanGoToTomb(const TombArtisanLive *c, WalkerQueryRecord *w, int32_t speed)
{
    int32_t tile = c->buildingGrid[w->destinationGridOffset];
    w->isGhost = 0;
    w->terrainUsage = WalkTerrainUsage;
    if (IsRoyalTomb(c, tile)) w->terrainUsage = TerrainUsageRoadsOrSite;
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = Artisan(c);
    if (w->direction == Arrived) {
        if (IsRoyalTomb(c, tile)) {
            w->actionState = TombArtisanActionWorking;
            w->waitTicks = 0;
        } else {
            w->actionState = TombArtisanActionReturning;
        }
    } else if (w->direction == Lost) {
        w->actionState = TombArtisanActionRoaming;
        w->waitTicks = 0;
    } else if (w->direction == Blocked) {
        c->removeRoute(c->userData, *c->currentWalker);
    }
}

/* The grand tomb is worked through the medium tomb object, as in the native table. */
static void ArtisanWork(const TombArtisanLive *c, WalkerQueryRecord *w)
{
    int32_t tile = c->buildingGrid[w->destinationGridOffset];
    const BuildingTypeRecord *home;
    w->isGhost = 0;
    if (tile == 0) {
        w->actionState = TombArtisanActionRoaming;
        w->waitTicks = 0;
        return;
    }
    home = &c->buildings[w->buildingId];
    if (home->state != BuildingStateInUse) {
        w->state = WalkerStateDead;
        return;
    }
    switch (c->buildings[tile].buildingType) {
    case SmallTombType: c->workTick(c->userData, c->smallTomb, tile, *c->currentWalker, TombArtisanActionReturning); break;
    case MediumTombType: case GrandTombType:
        c->workTick(c->userData, c->mediumTomb, tile, *c->currentWalker, TombArtisanActionReturning); break;
    case LargeTombType: c->workTick(c->userData, c->largeTomb, tile, *c->currentWalker, TombArtisanActionReturning); break;
    default:
        w->actionState = TombArtisanActionReturning;
        w->destinationX = home->roadAccessX;
        w->destinationY = home->roadAccessY;
        break;
    }
}

void WalkerTombArtisanActionLive(const TombArtisanLive *c)
{
    int32_t id = *c->currentWalker, speed, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    BuildingTypeRecord *home;
    if (++w->animationFrame >= ArtisanFrames) w->animationFrame = 0;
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
        w = Artisan(c);
        if (w->state == WalkerStateDead) {
            LeaveGuild(c, w->buildingId);
            c->buildings[w->buildingId].guildActiveTask = 0;
        }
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
            if (!(uint8_t)c->queuedForFerry(c->userData, id)) Artisan(c)->actionState = TombArtisanActionRoaming;
        }
        break;
    case TombArtisanActionRoaming: ArtisanLookForTask(c, w); break;
    case TombArtisanActionGoingToTomb: ArtisanGoToTomb(c, w, speed); break;
    case TombArtisanActionWorking: ArtisanWork(c, w); break;
    case TombArtisanActionReturning:
        w->isGhost = 0;
        w->terrainUsage = TerrainUsageRoadsOrSite;
        c->moveTicks(c->userData, id, speed);
        w = Artisan(c);
        if (w->direction == Arrived || w->direction == Lost || w->direction == Blocked) {
            if (w->direction == Blocked) {
                c->removeRoute(c->userData, *c->currentWalker);
                w = Artisan(c);
            }
            w->state = WalkerStateDead;
            LeaveGuild(c, w->buildingId);
        }
        break;
    default: break;
    }
    w = Artisan(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == WalkerActionDying)
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    else if (w->actionState == TombArtisanActionWorking)
        w->imageId = *c->workImage + (w->animationFrame >> 1) * 8 + direction;
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
}
