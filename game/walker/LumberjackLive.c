#include "walker/LumberjackLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,roadAccessX)==0x26 && offsetof(BuildingTypeRecord,storageLinkAmount)==0x3c,
    "lumberjack building fields");

enum { LumberjackFrames = 12, CutTicks = 300, RestTicks = 100, TreeFull = 0xff,
      MapWidth = 228 };

/* Arrival direction 8 = reached, 9 = route lost, 10 = cannot move. */
static void LumberjackArriveAtTree(const LumberjackLive *c, WalkerQueryRecord *w)
{
    int32_t g = w->gridOffset, other;
    w->actionState = LumberjackActionLookingForTree;
    if (c->treeGrowth[g] >= TreeFull) {
        other = c->walkerGrid[g];
        if (other == 0 || c->walkers[other].actionState != LumberjackActionCutting) w->actionState = LumberjackActionCutting;
    }
    w->waitTicks = 0;
    w->direction = w->previousDirection;
}

void WalkerLumberjackActionLive(const LumberjackLive *c)
{
    int32_t id = *c->currentWalker, speed, home, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    BuildingTypeRecord *b;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    w->terrainUsage = TerrainUsagePreferRoads;
    w->isGhost = 0;
    home = w->buildingId;
    b = &c->buildings[home];
    if (b->state != WalkerStateAlive) {
        w->state = WalkerStateDead;
        return;
    }
    if (++w->animationFrame >= LumberjackFrames) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case LumberjackActionHidden:
        w->isGhost = 1;
        break;
    case LumberjackActionResting:
        w->animationFrame = 0;
        w->imageId = *c->walkImage + *c->imageDirection;
        if (++w->waitTicks > RestTicks) {
            w->waitTicks = 0;
            if (!c->keepResting(c->userData, id))
                c->walkers[*c->currentWalker].actionState = LumberjackActionLookingForTree;
        }
        break;
    case LumberjackActionLookingForTree:
        if (--w->waitTicks <= 0) {
            if (c->findTree(c->userData, w->x, w->y, 0xff, 1)) {
                w = &c->walkers[*c->currentWalker];
                w->actionState = LumberjackActionGoingToTree;
                w->destinationX = (int16_t)*c->resultX;
                w->destinationY = (int16_t)*c->resultY;
            } else {
                w = &c->walkers[*c->currentWalker];
                w->state = WalkerStateDead;
            }
        }
        w->animationFrame = 0;
        break;
    case LumberjackActionGoingToTree:
        c->moveTicks(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == WalkerDirectionArrived) LumberjackArriveAtTree(c, w);
        else if (w->direction == WalkerDirectionLost) { w->actionState = WalkerActionDying; w->waitTicks = 0; }
        else if (w->direction == WalkerDirectionReroute) c->removeRoute(c->userData, *c->currentWalker);
        break;
    case LumberjackActionCutting:
        if (++w->waitTicks > CutTicks) {
            int32_t g = *c->gridBase + w->x + w->y * MapWidth;
            c->treeGrowth[g] = 0;
            c->updateTreeImage(c->userData, g);
            w = &c->walkers[*c->currentWalker];
            w->actionState = LumberjackActionReturningHome;
            w->destinationX = b->roadAccessX;
            w->destinationY = b->roadAccessY;
        }
        break;
    case LumberjackActionReturningHome:
        c->moveTicks(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == WalkerDirectionArrived) {
            w->state = WalkerStateDead;
            w->direction = w->previousDirection;
            c->buildings[w->buildingId].storageLinkAmount += 25;
        } else if (w->direction == WalkerDirectionLost) {
            w->actionState = WalkerActionDying;
        } else if (w->direction == WalkerDirectionReroute) {
            c->removeRoute(c->userData, *c->currentWalker);
        }
        break;
    default:
        w->actionState = LumberjackActionLookingForTree;
        w->waitTicks = 10;
        break;
    }
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) { direction += 8; *c->imageDirection = direction; }
    switch (w->actionState) {
    case WalkerActionDying: w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2]; break;
    case LumberjackActionCutting: w->imageId = *c->workImage + w->animationFrame * 8 + direction; break;
    case LumberjackActionLookingForTree: w->imageId = *c->walkImage + direction; break;
    case LumberjackActionReturningHome: w->imageId = *c->carryImage + w->animationFrame * 8 + direction; break;
    default: w->imageId = *c->walkImage + w->animationFrame * 8 + direction; break;
    }
}
