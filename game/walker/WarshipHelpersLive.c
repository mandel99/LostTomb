#include "walker/WarshipHelpersLive.h"
#include <stddef.h>
_Static_assert(offsetof(WalkerQueryRecord,attackTimer)==0x6b && offsetof(WalkerQueryRecord,combatDelay)==0x6a &&
    offsetof(WalkerQueryRecord,routeProgress)==0x3c && offsetof(WalkerQueryRecord,routeLength)==0x3e &&
    offsetof(BuildingTypeRecord,runtimeValueB4)==0xb4, "warship helper fields");

enum { WharfWaitTicks = 50, SailingToWharf = 11, Corpse = 4, DockQueue = 15, FaceTicks = 20, DockedTransport = 2,
    EnemyWalkerKind = 5, VolleyTicks = 100, ProjectileType = 60,
    Arrived = 8, Blocked = 9, Lost = 10, RouteBytes = 500 };

/* After 50 idle ticks the warship claims its wharf (+0xB4) and sails to the water
   tile beside it; the shared result tile is preserved for the caller. */
void WarshipWaitAtWharfLive(const WarshipHelpersLive *c, int32_t walkerId, int32_t *moving)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    BuildingTypeRecord *wharf;
    int32_t savedX, savedY;
    *moving = 0;
    if (++w->waitTicks < WharfWaitTicks) return;
    w->waitTicks = 0;
    if (w->buildingId == 0) return;
    wharf = &c->buildings[w->buildingId];
    savedX = *c->resultX;
    savedY = *c->resultY;
    wharf->runtimeValueB4 = (int16_t)walkerId;
    w->actionState = SailingToWharf;
    c->waterTileNextTo(c->userData, wharf->x, wharf->y, wharf->size);
    w->sourceX = w->x;
    w->sourceY = w->y;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    *c->resultX = savedX;
    *c->resultY = savedY;
    c->detachSlot(c->userData, walkerId);
}

void WarshipReturnToDockLive(const WarshipHelpersLive *c, int32_t walkerId, int32_t *moving)
{
    WalkerQueryRecord *w;
    c->updateBoatSpeed(c->userData, walkerId, 0);
    w = &c->walkers[walkerId];
    if (w->direction == Arrived) {
        w->waitTicks = 0;
        *moving = 0;
        if (c->orderRank(c->userData, w->entertainmentBuildingId) >= 1 &&
            c->findBestDock(c->userData, walkerId) != w->entertainmentBuildingId) {
            c->assignDock(c->userData, walkerId);
            return;
        }
        c->enqueue(c->userData, walkerId, w->entertainmentBuildingId);
        w->actionState = DockQueue;
    } else if (w->direction == Blocked) {
        c->detachSlot(c->userData, walkerId);
    } else if (w->direction == Lost) {
        w->actionState = Corpse;
    }
}

/* The attack timer (+0x6B) waits for the type's fire delay, then looks for an enemy in
   range; +0x6A runs a 100-tick volley whose first tick launches the projectile. */
void WarshipFireAtEnemyLive(const WarshipHelpersLive *c, int32_t walkerId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    uint8_t timer = ++w->attackTimer;
    if (timer > WalkerTypeStatsRow(c->walkerTypeStats, w->type)->missileDelay) {
        w->attackTimer = 0;
        w->combatDelay = c->findEnemy(c->userData, walkerId, WalkerTypeStatsRow(c->walkerTypeStats, w->type)->missileRange) ? 1 : 0;
    }
    if (w->combatDelay == 0) return;
    if (w->combatDelay == 1)
        c->fireProjectile(c->userData, walkerId, w->x, w->y, *c->resultX, *c->resultY, ProjectileType);
    if (++w->combatDelay > VolleyTicks) w->combatDelay = 0;
}

void WarshipFaceEnemyLive(const WarshipHelpersLive *c, int32_t walkerId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    const WalkerQueryRecord *enemy;
    if (++w->waitTicks < FaceTicks) return;
    w->waitTicks = 0;
    if (w->transportState154 == DockedTransport) return;
    enemy = &c->walkers[c->nearestEnemy(c->userData, walkerId, EnemyWalkerKind)];
    w->previousDirection = c->targetDirection(c->userData, w->x, w->y, enemy->x, enemy->y);
}

/* Next direction of a routed walker, 8 at the end of its route; without a route the
   general direction decides between arrived (8) and lost (10). */
uint32_t WalkerPeekRouteDirectionLive(const WarshipHelpersLive *c, int32_t walkerId)
{
    const WalkerQueryRecord *w = &c->walkers[walkerId];
    if (w->slotLinkId > 0) {
        if (w->routeProgress >= w->routeLength) return Arrived;
        return c->routeBytes[w->slotLinkId * RouteBytes + w->routeProgress];
    }
    if (c->generalDirection(c->userData, w->x, w->y, w->destinationX, w->destinationY) == Arrived) return Arrived;
    return Lost;
}
