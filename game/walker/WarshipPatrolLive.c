#include "walker/WarshipPatrolLive.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(offsetof(WalkerQueryRecord, reserved06a) == 0x6a, "missile animation and tick offsets");
_Static_assert(offsetof(WalkerQueryRecord, savedSourceX) == 0x14c, "patrol coordinates");
_Static_assert(offsetof(WalkerQueryRecord, transportOrder15c) == 0x15c, "secondary action");
_Static_assert(sizeof(WalkerTypeProperties) == 0x38, "property stride");
_Static_assert(offsetof(WalkerTypeProperties, missileRange) == 0x18, "missile range");
_Static_assert(offsetof(WalkerTypeProperties, missileDelay) == 0x1c, "missile delay");

static int32_t Distance(const WarshipPatrolLiveState *c,
    int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int32_t dx = (int32_t)x1 - x2, dy = (int32_t)y1 - y2;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    *c->distanceDx = dx;
    *c->distanceDy = dy;
    return dx >= dy ? dx : dy;
}

static void FireAndAdvance(const WarshipPatrolLiveState *c, int32_t id,
    WalkerQueryRecord *w, const WalkerQueryRecord *target)
{
    if (w->reserved06a[0] == 0) return;
    if (w->reserved06a[0] == 1) {
        (void)WalkerProjectileCreate(c->projectiles, id,
            w->x, w->y, target->x, target->y, Javelin);
    }
    /* Native reloads the animation byte after projectile creation. */
    w->reserved06a[0] = (uint8_t)(w->reserved06a[0] + 1u);
    if (w->reserved06a[0] > 100) w->reserved06a[0] = 0;
}

static int32_t FindEnemy(const WarshipPatrolLiveState *c, int32_t id, int32_t range)
{
    return WarshipFindEnemy(c->walkers, c->properties, id, range,
        c->enemyX, c->enemyY, c->enemyBestDistance, c->distanceDx,
        c->distanceDy);
}

static void ResumePatrol(const WarshipPatrolLiveState *c, int32_t id,
    WalkerQueryRecord *w)
{
    w->transportOrder15c = 0x16;
    w->destinationX = w->savedSourceX;
    w->destinationY = w->savedSourceY;
    WalkerDetachSlotLink(c->walkers, c->slotWalkers, id);
}

void WarshipPatrolLive(const WarshipPatrolLiveState *c,
    int32_t id, int32_t *moving)
{
    WalkerQueryRecord *w = c->walkers + id;
    int32_t targetId;
    const WalkerQueryRecord *target;
    switch (w->transportOrder15c) {
    case 9: {
        targetId = w->targetWalkerId;
        if (w->actionState != WarshipActionHunting) w->transportOrder15c = 0x16;
        target = c->walkers + targetId;
        int32_t d = Distance(c, w->x, w->y, target->x, target->y);
        uint8_t shoot = 0;
        if (d < c->properties[w->type].missileRange) {
            w->reserved06a[1] = (uint8_t)(w->reserved06a[1] + 1u);
            if ((int32_t)w->reserved06a[1] > c->properties[w->type].missileDelay) {
                w->reserved06a[1] = 0;
                shoot = (uint8_t)(targetId != 0);
            }
        }
        /* Unlike mode 0x15, mode 9 resets the animation unless firing now. */
        w->reserved06a[0] = shoot;
        FireAndAdvance(c, id, w, target);
        c->moveToAttack(c->userData, id, moving);
        if (w->direction == WalkerDirectionArrived) {
            w->transportOrder15c = 0x10;
            WalkerDetachSlotLink(c->walkers, c->slotWalkers, id);
        }
        return;
    }
    case 0x10:
        if (w->actionState != WarshipActionHunting) w->transportOrder15c = 0x16;
        targetId = FindEnemy(c, id, 228);
        if (targetId != 0) {
            target = c->walkers + targetId;
            w->transportOrder15c = 9;
            w->direction = w->previousDirection;
            w->destinationX = target->x;
            w->destinationY = target->y;
            w->targetWalkerId = (int16_t)targetId;
            WalkerDetachSlotLink(c->walkers, c->slotWalkers, id);
            return;
        }
        break;
    case 0x15:
        if (w->actionState != WarshipActionPatrolling) w->transportOrder15c = 0x10;
        if (Distance(c, w->x, w->y, w->savedSourceX, w->savedSourceY) < 10) {
            targetId = w->targetWalkerId;
            target = c->walkers + targetId;
            if (Distance(c, w->x, w->y, target->x, target->y) <
                c->properties[w->type].missileRange) {
                w->reserved06a[1] = (uint8_t)(w->reserved06a[1] + 1u);
                if ((int32_t)w->reserved06a[1] > c->properties[w->type].missileDelay) {
                    w->reserved06a[1] = 0;
                    w->reserved06a[0] = (uint8_t)(targetId != 0);
                }
                FireAndAdvance(c, id, w, target);
                c->moveToAttack(c->userData, id, moving);
                if (w->direction != WalkerDirectionArrived) return;
            }
        }
        ResumePatrol(c, id, w);
        return;
    case 0x16:
        targetId = FindEnemy(c, id,
            (int32_t)((uint32_t)c->properties[w->type].missileRange + 10u));
        if (w->actionState != WarshipActionPatrolling) w->transportOrder15c = 0x10;
        if (targetId != 0) {
            target = c->walkers + targetId;
            if (Distance(c, w->savedSourceX, w->savedSourceY, target->x, target->y) < 10) {
                w->transportOrder15c = 0x15;
                w->targetWalkerId = (int16_t)targetId;
                w->direction = w->previousDirection;
                w->destinationX = target->x;
                w->destinationY = target->y;
                WalkerDetachSlotLink(c->walkers, c->slotWalkers, id);
                return;
            }
        }
        break;
    default:
        return;
    }
    c->moveShip(c->userData, id, 0);
    if (w->direction == WalkerDirectionArrived) *moving = 0;
}
