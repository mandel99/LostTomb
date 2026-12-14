#include "walker/WallSentryLive.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,useCrossCountry)==0x0c && offsetof(WalkerQueryRecord,attackTimer)==0x6b &&
    offsetof(WalkerQueryRecord,currentHeight)==0x78 && offsetof(WalkerQueryRecord,crossCountryTerrainTimer)==0x40 &&
    offsetof(WalkerQueryRecord,maxRoamLength)==0x42 && offsetof(WalkerQueryRecord,gridOffset)==0x20 &&
    offsetof(BuildingTypeRecord,walkerId)==0x2a, "wall sentry layout");

enum {   RouteReached = 8, RouteFinished = 9, RouteLost = 10,
     WallTerrain = 0x4000, GatehouseTerrain = 0x8000,
    WalkGroup = 93, CorpseGroup = 94, ShootGroup = 95 /* 0x00F55E9C, 0x00F55EA4, 0x00F55EAC */ };

static WalkerQueryRecord *Current(const WallSentryLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int OnTower(uint8_t state)
{
    return state == WallSentryActionClimbing || state == WalkerActionWaitingForFerry || state == WalkerActionOnFerry;
}

static void ReturnHome(const WallSentryLive *c)
{
    WalkerQueryRecord *w = Current(c);

    w->actionState = WallSentryActionReturning;
    w->destinationX = w->sourceX;
    w->destinationY = w->sourceY;
    c->detachSlot(c->userData, *c->currentWalker);
}

static void Climb(const WallSentryLive *c, const BuildingTypeRecord *tower, int32_t speed)
{
    WalkerQueryRecord *w = Current(c);

    w->terrainUsage = TerrainUsageSoldier;
    w->isGhost = 0;
    w->heightAdjustedTicks = 0;
    c->move(c->userData, *c->currentWalker, speed);
    w = Current(c);
    if (w->direction == RouteFinished || w->direction == RouteLost) {
        w->state = WalkerStateDead;
    } else if (w->direction == RouteReached) {
        c->detachFromTile(c->userData, *c->currentWalker);
        w = Current(c);
        w->x = w->sourceX = tower->x;
        w->y = w->sourceY = tower->y;
        w->gridOffset = *c->gridOrigin + w->x + w->y * 228;
        c->attachToTile(c->userData, *c->currentWalker);
        Current(c)->actionState = WallSentryActionPatrolling;
        c->detachSlot(c->userData, *c->currentWalker);
    }
}

static void Shoot(const WallSentryLive *c)
{
    WalkerQueryRecord *w;
    const int32_t *stats;

    c->advanceTicks(c->userData, *c->currentWalker, 1);
    w = Current(c);
    ++w->attackTimer;
    stats = c->walkerTypeStats + w->type * 14;
    if ((int32_t)w->attackTimer <= stats[6]) return;
    if (c->findTarget(c->userData, *c->currentWalker, stats[5]) == 0) {
        ReturnHome(c);
        return;
    }
    c->playSound(c->userData, *c->currentWalker, 9, 2);
    w = Current(c);
    w->direction = (uint8_t)c->targetDirection(c->userData, w->x, w->y, *c->resultX, *c->resultY);
    w->attackTimer = 0;
    c->createProjectile(c->userData, *c->currentWalker, w->x, w->y, *c->resultX, *c->resultY, Javelin);
}

static void Image(const WallSentryLive *c, WalkerQueryRecord *w)
{
    int32_t dir = (int8_t)w->direction - *c->orientation;

    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    if (w->actionState == WalkerActionDying)
        w->imageId = c->imageGroups[CorpseGroup][0] + c->corpseOffsets[w->waitTicks / 2];
    else if (w->actionState == WallSentryActionShooting)
        w->imageId = c->imageGroups[ShootGroup][0] + c->shotOffsets[w->attackTimer >> 1] * 8 + dir;
    else
        w->imageId = c->imageGroups[WalkGroup][0] + w->animationFrame * 8 + dir;
}

void WalkerWallSentryActionLive(const WallSentryLive *c)
{
    int32_t id = *c->currentWalker, speed;
    WalkerQueryRecord *w = &c->walkers[id];
    const BuildingTypeRecord *tower;
    uint32_t terrain;

    w->terrainUsage = TerrainUsageWalls;
    w->useCrossCountry = 0;
    w->isGhost = 1;
    w->heightAdjustedTicks = 10;
    w->maxRoamLength = 800;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    tower = &c->buildings[w->buildingId];
    if (tower->state != BuildingStateInUse || tower->walkerId != id) w->state = WalkerStateDead;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    if (!OnTower(w->actionState)) c->checkTarget(c->userData, id);
    id = *c->currentWalker;
    w = &c->walkers[id];
    switch (w->actionState) {
    case WalkerActionFighting:
        c->playSound(c->userData, id, 9, 2);
        c->melee(c->userData, *c->currentWalker);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case WallSentryActionPatrolling:
        w->animationFrame = 0;
        if (++w->waitTicks <= 40) break;
        w->waitTicks = 0;
        if (c->findRoamTile(c->userData, id) == 0) break;
        w = Current(c);
        w->actionState = WallSentryActionWalking;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
        c->detachSlot(c->userData, *c->currentWalker);
        break;
    case WallSentryActionClimbing:
        Climb(c, tower, speed);
        break;
    case WallSentryActionWalking:
        c->move(c->userData, id, speed);
        w = Current(c);
        if (w->direction == RouteFinished || w->direction == RouteLost) w->actionState = WallSentryActionPatrolling;
        else if (w->direction == RouteReached) ReturnHome(c);
        break;
    case WallSentryActionReturning:
        c->move(c->userData, id, speed);
        w = Current(c);
        if (w->direction == RouteFinished || w->direction == RouteLost) w->state = WalkerStateDead;
        else if (w->direction == RouteReached) w->actionState = WallSentryActionPatrolling;
        break;
    case WallSentryActionShooting:
        Shoot(c);
        break;
    case WalkerActionOnFerry:
        w->terrainUsage = TerrainUsageSoldier;
        w->imageId = 0;
        w->cartImageId = 0;
        break;
    case WalkerActionWaitingForFerry:
        w->terrainUsage = TerrainUsageSoldier;
        w->animationFrame = 0;
        if (++w->waitTicks <= 100) break;
        w->waitTicks = 0;
        if ((uint8_t)c->queuedForFerry(c->userData, id) != 0) break;
        Current(c)->state = WalkerStateDead;
        break;
    default:
        w->actionState = WallSentryActionPatrolling;
        break;
    }
    w = Current(c);
    terrain = c->terrain[w->gridOffset];
    if ((terrain & WallTerrain) != 0) w->currentHeight = 18;
    else if ((terrain & GatehouseTerrain) != 0) w->crossCountryTerrainTimer = 24;
    else if (!OnTower(w->actionState)) w->state = WalkerStateDead;
    if (w->crossCountryTerrainTimer != 0) {
        --w->crossCountryTerrainTimer;
        w->heightAdjustedTicks = 0;
    }
    Image(c, w);
}
