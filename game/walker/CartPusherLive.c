#include "walker/CartPusherLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"

#include <string.h>
#include "scenario/PlayerRecord.h"
#include "simulation/FloodStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"

enum {
    GroupWalk = 82,  /* 0x00F55E44 */
    GroupDeath = 83, /* 0x00F55E4C */
    };

/* Native 0x005DC23C: cart offset from the pusher, by image direction. */
static const int8_t cartOffsets[8][2] = {
    {13, -7}, {18, -1}, {12, 7}, {0, 11}, {-13, 6}, {-18, -1}, {-13, -7}, {0, -12}};

static WalkerQueryRecord *Current(const CartPusherLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* Resources 0x0C, 0x18-0x1A, 0x1E and 0x23 sit on the far side of the cart. */
static int CartReversed(uint8_t resource)
{
    switch (resource) {
    case Bricks: case PlainStone: case Limestone: case Granite: case Sandstone: case Marble: return 1;
    default: return 0;
    }
}

static const ScenarioPlayerRuntime *Player(const CartPusherLive *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

/* Direction 9: the route ended; stand still unless the tile is a ferry landing. */
static void RouteEnded(const CartPusherLive *c)
{
    WalkerQueryRecord *w;
    c->removeRoute(c->userData, *c->currentWalker);
    w = Current(c);
    if (c->landRouting[w->gridOffset] != 2) w->actionState = CartPusherActionWaiting;
    w->waitTicks = 0;
}

static void CheckDestination(const CartPusherLive *c)
{
    WalkerQueryRecord *w = Current(c);
    if (c->buildings[w->entertainmentBuildingId].state != BuildingStateInUse) w->state = WalkerStateDead;
}

/* Push towards a storage yard, granary, other building or recruiter. */
static void PushCart(const CartPusherLive *c, int32_t speed, uint8_t arrived,
    uint8_t blockedAction, int destinationCheck)
{
    WalkerQueryRecord *w;
    c->cartImage(c->userData, *c->currentWalker);
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = Current(c);
    if (w->direction == WalkerDirectionArrived) w->actionState = arrived;
    else if (w->direction == WalkerDirectionReroute) RouteEnded(c);
    else if (w->direction == WalkerDirectionLost) {
        if (blockedAction != 0) {
            w->actionState = blockedAction;
            w->waitTicks = 0;
        } else {
            w->state = WalkerStateDead;
        }
    }
    if (destinationCheck) CheckDestination(c);
}

/* Unload after `delay` ticks; returns 1 when the unload ran. */
static int UnloadReady(const CartPusherLive *c, int16_t delay)
{
    WalkerQueryRecord *w;
    c->cartImage(c->userData, *c->currentWalker);
    w = Current(c);
    ++w->waitTicks;
    return w->waitTicks > delay;
}

static void ChooseDestination(const CartPusherLive *c, int32_t network)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Current(c);
    const BuildingTypeRecord *home = &c->buildings[w->buildingId];
    const int32_t resource = home->resourceId;
    const uint16_t trade = (uint16_t)Player(c)->tradeStatus[resource];
    uint32_t target;
    *c->understaffed = 0;
    if (Player(c)->resourceStockpiled[resource] == 0 && trade != 2 && trade != 4)
        c->removeRoute(c->userData, id);
    target = c->chooseDestination(c->userData, *c->currentWalker, network);
    w = Current(c);
    w->waitTicks = 0;
    if (target == 0) {
        w->reserved066[0] = *c->understaffed != 0 ? 2 : 1;
        w->animationFrame = 0;
        return;
    }
    switch (c->buildings[target].buildingType) {
    case Granary: case GranaryUp: w->actionState = CartPusherActionToGranary; break;
    case StorageYard: case StorageRoom: case StorageYardUp: w->actionState = CartPusherActionToStorageYard; break;
    case Recruiter: w->actionState = CartPusherActionToRecruiter; break;
    default: w->actionState = CartPusherActionToWorkshop; break;
    }
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    w->animationFrame = 0;
}

static void WaitForDestination(const CartPusherLive *c, int32_t grid, int32_t network)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t id = *c->currentWalker;
    const int32_t homeId = w->buildingId;
    const int8_t routing = (int8_t)c->landRouting[grid];
    const BuildingTypeRecord *home;
    c->cartImage(c->userData, id);
    w = Current(c);
    if (routing < 0 || routing > 2) w->state = WalkerStateDead;
    home = &c->buildings[homeId];
    if (home->state != BuildingStateInUse ||
        (home->walkerId != *c->currentWalker && home->shipwrightBoatId != *c->currentWalker))
        w->state = WalkerStateDead;
    if (++w->waitTicks > 30) ChooseDestination(c, network);
    else w->animationFrame = 0;
}

void WalkerCartPusherActionLive(const CartPusherLive *c)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    const int32_t grid = w->gridOffset;
    int32_t network, direction, amount;

    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    w->terrainUsage = TerrainUsageRoads;
    network = c->roadNetworks[grid];
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, *c->currentWalker);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, *c->currentWalker);
        break;
    case CartPusherActionWaiting:
        WaitForDestination(c, grid, network);
        break;
    case CartPusherActionToStorageYard:
        PushCart(c, speed, CartPusherActionAtStorageYard, 0, 1);
        break;
    case CartPusherActionToGranary:
        PushCart(c, speed, CartPusherActionAtGranary, CartPusherActionWaiting, 1);
        break;
    case CartPusherActionToWorkshop:
        PushCart(c, speed, CartPusherActionAtWorkshop, 0, 0);
        break;
    case CartPusherActionToRecruiter:
        PushCart(c, speed, CartPusherActionAtRecruiter, 0, 0);
        break;
    case CartPusherActionAtStorageYard:
        if (UnloadReady(c, 10)) {
            w = Current(c);
            (void)c->followLink(c->userData, w->entertainmentBuildingId);
            w = Current(c);
            amount = c->storageDeliver(c->userData, w->owner, w->entertainmentBuildingId,
                w->resourceId, (int16_t)w->destinationPayload074);
            c->finish(c->userData, amount, *c->currentWalker, network);
        }
        Current(c)->animationFrame = 0;
        break;
    case CartPusherActionAtGranary:
        if (UnloadReady(c, 5)) {
            w = Current(c);
            amount = c->granaryAdd(c->userData, w->entertainmentBuildingId, w->resourceId, 1,
                (int16_t)w->destinationPayload074);
            c->finish(c->userData, amount, *c->currentWalker, network);
        }
        Current(c)->animationFrame = 0;
        break;
    case CartPusherActionAtWorkshop:
        if (UnloadReady(c, 5)) {
            w = Current(c);
            amount = c->workshopAdd(c->userData, w->entertainmentBuildingId,
                (int16_t)w->destinationPayload074, w->resourceId);
            c->finish(c->userData, amount, *c->currentWalker, network);
        }
        Current(c)->animationFrame = 0;
        break;
    case CartPusherActionAtRecruiter:
        if (UnloadReady(c, 5)) {
            w = Current(c);
            amount = c->recruiterAdd(c->userData, w->entertainmentBuildingId,
                (int16_t)w->destinationPayload074, w->resourceId);
            c->finish(c->userData, amount, *c->currentWalker, network);
        }
        Current(c)->animationFrame = 0;
        break;
    case CartPusherActionReturning: {
        const int32_t home = w->buildingId;
        if (c->isFarm(c->userData, home) && c->farmOccupied(c->userData, home) &&
            (*c->floodState == FloodStateImminent || *c->floodState == FloodStateRising || *c->floodState == FloodStateCrest)) {
            c->removeRoute(c->userData, *c->currentWalker);
            Current(c)->state = WalkerStateDead;
            return;
        }
        c->cartImage(c->userData, *c->currentWalker);
        c->moveTicks(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == WalkerDirectionArrived) {
            w->actionState = CartPusherActionWaiting;
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->removeRoute(c->userData, *c->currentWalker);
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        }
        break;
    }
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        c->cartImage(c->userData, *c->currentWalker);
        w = Current(c);
        w->imageId = c->imageGroups[GroupWalk][0] + *c->imageDirection + 1;
        if (++w->waitTicks > 100) {
            w->waitTicks = 0;
            if (!c->queuedForFerry(c->userData, *c->currentWalker)) Current(c)->actionState = CartPusherActionWaiting;
        }
        break;
    case WalkerActionOnFerry:
        w->imageId = 0;
        if (w->cartImageId != 0) w->cartImageId = 0;
        break;
    default:
        w->actionState = CartPusherActionWaiting;
        break;
    }

    w = Current(c);
    direction = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == WalkerActionDying) {
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + c->imageGroups[GroupDeath][0];
        w->cartImageId = 0;
    } else if (w->actionState != WalkerActionOnFerry) {
        w->imageId = c->imageGroups[GroupWalk][0] + w->animationFrame * 8 + direction;
    }
    if (w->cartImageId != 0) {
        w->cartImageId += direction;
        if (CartReversed(w->resourceId) || (w->resourceId == ResourceNone && CartReversed(w->reserved07a))) {
            direction += 4;
            if (direction >= 8) direction -= 8;
        }
        w->cartOffsetX = cartOffsets[direction][0];
        w->cartOffsetY = cartOffsets[direction][1];
    }
}
