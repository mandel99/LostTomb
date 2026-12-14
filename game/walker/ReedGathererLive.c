#include "walker/ReedGathererLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"

enum { GatherTicks = 300, RestTicks = 100, SearchDelay = 10, ReedsFull = 0xff,
      MapWidth = 228 };

void WalkerReedGathererActionLive(const ReedGathererLive *c)
{
    int32_t id = *c->currentWalker, speed, home, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    w->terrainUsage = TerrainUsagePreferRoads;
    w->isGhost = 0;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    home = w->buildingId;
    if (home && c->buildings[home].state != WalkerStateAlive) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case ReedGathererActionHidden:
        w->isGhost = 1;
        break;
    case ReedGathererActionResting:
        w->imageId = *c->walkImage + *c->imageDirection;
        w->animationFrame = 0;
        if (++w->waitTicks > RestTicks) {
            w->waitTicks = 0;
            if (!c->keepResting(c->userData, id))
                c->walkers[*c->currentWalker].actionState = ReedGathererActionLookingForReeds;
        }
        break;
    case ReedGathererActionLookingForReeds:
        if (++w->waitTicks > SearchDelay) {
            if (*c->gatheringBlocked ||
                !c->findReeds(c->userData, w->x, w->y, 0xff, 0x40000)) {
                id = *c->currentWalker;
                c->walkers[id].state = WalkerStateDead;
                c->detachTile(c->userData, id);
                return;
            }
            w = &c->walkers[*c->currentWalker];
            w->actionState = ReedGathererActionGoingToReeds;
            w->destinationX = (int16_t)*c->resultX;
            w->destinationY = (int16_t)*c->resultY;
        }
        w->animationFrame = 0;
        break;
    case ReedGathererActionGoingToReeds:
        c->moveTicks(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == WalkerDirectionArrived) {
            int32_t g = w->gridOffset, other;
            if (c->reedGrowth[g] >= ReedsFull &&
                ((other = c->walkerGrid[g]) == 0 || c->walkers[other].actionState != ReedGathererActionGathering)) {
                w->actionState = ReedGathererActionGathering;
                w->waitTicks = 0;
                w->direction = w->previousDirection;
            } else {
                w->actionState = ReedGathererActionLookingForReeds;
                w->waitTicks = 0;
            }
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->removeRoute(c->userData, *c->currentWalker);
            w = &c->walkers[*c->currentWalker];
            w->direction = w->previousDirection;
        }
        break;
    case ReedGathererActionGathering:
        if (++w->waitTicks > GatherTicks) {
            int32_t g = *c->gridBase + w->x + w->y * MapWidth;
            home = w->buildingId;
            c->reedGrowth[g] = 0;
            c->updateReedImage(c->userData, g);
            w = &c->walkers[*c->currentWalker];
            w->actionState = ReedGathererActionReturningHome;
            w->destinationX = c->buildings[home].roadAccessX;
            w->destinationY = c->buildings[home].roadAccessY;
        }
        break;
    case ReedGathererActionReturningHome:
        c->moveTicks(c->userData, id, speed);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == WalkerDirectionArrived) {
            w->state = WalkerStateDead;
            c->buildings[w->buildingId].storageLinkAmount += 50;
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->removeRoute(c->userData, *c->currentWalker);
            w = &c->walkers[*c->currentWalker];
            w->direction = w->previousDirection;
        }
        break;
    default:
        w->actionState = ReedGathererActionLookingForReeds;
        break;
    }
    w = &c->walkers[*c->currentWalker];
    if (++w->animationFrame >= (w->actionState == ReedGathererActionGathering ? 15 : 12)) w->animationFrame = 0;
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) { direction += 8; *c->imageDirection = direction; }
    switch (w->actionState) {
    case ReedGathererActionGathering: w->imageId = *c->workImage + w->animationFrame * 8 + direction; break;
    case ReedGathererActionLookingForReeds: w->imageId = *c->walkImage + direction; break;
    case ReedGathererActionReturningHome: w->imageId = *c->carryImage + w->animationFrame * 8 + direction; break;
    case WalkerActionDying: w->imageId = *c->deathImage + (w->waitTicks >= 8 ? 7 : w->waitTicks); break;
    case WalkerActionFighting: w->imageId = *c->walkImage + direction; break;
    default: w->imageId = *c->walkImage + w->animationFrame * 8 + direction; break;
    }
}
