#include "walker/CombatTargetScanLive.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(sizeof(WalkerQueryRecord) == 0x184, "walker stride");
_Static_assert(offsetof(WalkerQueryRecord, transportState130) == 0x130, "priority flag");
_Static_assert(offsetof(WalkerQueryRecord, actionState) == 0x38, "action");
_Static_assert(offsetof(WalkerTypeProperties, missileRange) == 0x18, "range");
_Static_assert(sizeof(WalkerTypeProperties) == 0x38, "property stride");

/* x86 subtraction wraps, including extreme signed coordinate differences. */
static int32_t WrappedSub(int32_t a, int32_t b)
{
    uint32_t bits = (uint32_t)a - (uint32_t)b;
    if (bits <= INT32_MAX) return (int32_t)bits;
    return -1 - (int32_t)(UINT32_MAX - bits);
}
static int32_t AxisDistance(int32_t a, int32_t b)
{
    return a >= b ? WrappedSub(a,b) : WrappedSub(b,a);
}

/* 0x004BCF70 */
int32_t WalkerCombatTargetAt(const CombatTargetScanContext *c,
    int32_t x, int32_t y, int32_t initialDistance)
{
    int32_t best = 0, bestPriority = 0;
    *c->bestDistance = initialDistance;
    for (int32_t id = 1; id < WalkerRecordCount; ++id) {
        const WalkerQueryRecord *w = &c->walkers[id];
        int32_t priority, tx, ty, dx, dy, distance;
        uint8_t type;
        if (w->state != WalkerStateAlive || WalkerGroupStatusNonnegative(c->walkers,c->formations,id) != 0 || w->actionState == WalkerActionDying) continue;
        type = w->type;
        /* Native jump table at 0x004BD1F4 / 0x004BD208. */
        switch (type) {
        case Archer: case Infantry: case Charioteer: priority = 17; break;
        case TradeShip: case FishingBoat: priority = 5; break;
        case Transport: priority = w->transportState130 != 0 ? 25 : 10; break;
        case Warship: priority = 15; break;
        default: continue;
        }
        tx = w->x;
        ty = w->y;
        dx = AxisDistance(x,tx);
        *c->distanceX = dx;
        dy = AxisDistance(y,ty);
        *c->distanceY = dy;
        distance = dx >= dy ? dx : dy;
        if (type >= 0x0b && type <= 0x0d &&
            distance > c->properties[c->walkers[*c->currentWalkerId].type].missileRange) continue;
        if (WrappedSub(priority,distance) > WrappedSub(bestPriority,*c->bestDistance) &&
            WalkerProjectilePathClear(c->projectile,x,y,tx,ty) != 0) {
            *c->bestDistance = distance;
            best = id;
            bestPriority = priority;
        }
    }
    if (best != 0) {
        int32_t tx = c->walkers[best].x;
        int32_t ty = c->walkers[best].y;
        *c->resultY = ty;
        *c->resultX = tx;
    }
    return best;
}

/* 0x004BCF40: wrapper retains the full return value in EAX. */
int32_t WalkerCombatTargetFromWalker(const CombatTargetScanContext *c,
    int32_t walkerId, int32_t initialDistance)
{
    int32_t y = c->walkers[walkerId].y;
    int32_t x = c->walkers[walkerId].x;
    return WalkerCombatTargetAt(c,x,y,initialDistance);
}
