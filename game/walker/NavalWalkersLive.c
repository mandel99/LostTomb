#include "walker/NavalWalkersLive.h"
#include "scenario/PlayerRecord.h"
#include "walker/WalkerMotionIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,runtimeValueB4)==0xb4 && offsetof(WalkerQueryRecord,hitPoints)==0x128 &&
    offsetof(WalkerQueryRecord,isBoat)==0x76, "transport ship fields");

enum { ShipFrames = 12, DamagedPercent = 15, SinkFrames = 0x21, WreckFrames = 0x16,
    Arrived = 8, Blocked = 9, Lost = 10, };

static WalkerQueryRecord *Ship(const TransportShipLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* The dock keeps the id of the ship lying on its water tile. */
static void MarkDock(const TransportShipLive *c, int32_t dock)
{
    BuildingTypeRecord *b = &c->buildings[dock];
    WalkerQueryRecord *w;
    c->waterTileNextTo(c->userData, b->x, b->y, b->size);
    w = Ship(c);
    b->runtimeValueB4 = (int16_t)(*c->resultX == w->x && *c->resultY == w->y ? *c->currentWalker : 0);
}

static void ShipToExit(const TransportShipLive *c, WalkerQueryRecord *w, int32_t speed)
{
    w->destinationX = *c->exitPointX;
    w->destinationY = *c->exitPointY;
    c->moveTicks(c->userData, *c->currentWalker, speed);
    w = Ship(c);
    if (w->direction == Arrived) {
        w->actionState = TransportShipActionLeft;
        c->removeRoute(c->userData, *c->currentWalker);
    } else if (w->direction == Blocked) {
        c->removeRoute(c->userData, *c->currentWalker);
    } else if (w->direction == Lost) {
        w->actionState = WalkerActionDying;
    }
}

static void ShipImage(const TransportShipLive *c, int32_t moving)
{
    WalkerQueryRecord *w = Ship(c);
    int32_t direction = (int8_t)w->direction >= 8 ? (int8_t)w->previousDirection : (int8_t)w->direction, frame;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) *c->imageDirection = direction + 8;
    if (w->actionState == WalkerActionDying) {
        if (w->waitTicks < SinkFrames) {
            int32_t swept = (uint8_t)c->sweepHasPassed(c->userData, w->x, w->y);
            w = Ship(c);
            w->imageId = (swept ? *c->sweptSinkImage : *c->sinkImage) + w->waitTicks / 3 + *c->imageDirection / 8;
        } else {
            frame = w->waitTicks - SinkFrames;
            if (frame > WreckFrames) frame = WreckFrames;
            w->imageId = *c->wreckImage + frame;
        }
    } else if (moving) {
        int32_t swept = (uint8_t)c->sweepHasPassed(c->userData, w->x, w->y);
        w = Ship(c);
        w->imageId = (swept ? *c->sweptSailImage : *c->sailImage) + w->animationFrame / 3 * 8 + *c->imageDirection;
    } else {
        int32_t swept = (uint8_t)c->sweepHasPassed(c->userData, w->x, w->y);
        w = Ship(c);
        w->imageId = (swept ? *c->sweptIdleImage : *c->idleImage) + *c->imageDirection;
    }
    if (*c->selectedTransport == *c->currentWalker && *c->selectedTransportActive)
        w->cartImageId = *c->markerImage + w->animationFrame * 8 / 12;
}

void WalkerTransportShipActionLive(const TransportShipLive *c)
{
    int32_t moving = 1, speed, dock, percent, id;
    WalkerQueryRecord *w;
    c->floodMoveToDry(c->userData, c->floodWorld, *c->currentWalker);
    id = *c->currentWalker;
    w = &c->walkers[id];
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    dock = w->buildingId;
    if (dock) {
        MarkDock(c, dock);
        w = Ship(c);
    }
    w->isGhost = 0;
    w->isBoat = 1;
    w->cartImageId = 0;
    if (++w->animationFrame >= ShipFrames) w->animationFrame = 0;
    if (c->buildings[dock].state != BuildingStateInUse) w->actionState = WalkerActionDying;
    if (w->hitPoints <= 0) w->actionState = WalkerActionDying;
    percent = c->scaleToPercent(c->userData, w->hitPoints, w->maximumHitPoints);
    w = Ship(c);
    if (w->actionState != TransportShipActionSailingToDock && w->actionState != TransportShipActionDocked && w->actionState != WalkerActionDying &&
        percent <= DamagedPercent && percent > 0)
        c->assignDock(c->userData, *c->currentWalker);
    w = Ship(c);
    id = *c->currentWalker;
    switch (w->actionState) {
    case WalkerActionDying: c->sink(c->userData, id); break;
    case TransportShipActionWaitingAtBuilding: c->waitAtBuilding(c->userData, id, dock, &moving); break;
    case TransportShipActionMoving: c->moveToDock(c->userData, id, &moving); break;
    case TransportShipActionEvading: c->evade(c->userData, id, &moving); break;
    case TransportShipActionSailingToDock: c->sailToDock(c->userData, id, &moving); break;
    case TransportShipActionSailingToLegion: c->sailToLegion(c->userData, id, &moving); break;
    case TransportShipActionSailingToLanding: c->sailToLanding(c->userData, id, &moving); break;
    case TransportShipActionLanding: case TransportShipActionRelanding:
        w->isGhost = 0;
        w->waitTicks = 0;
        c->sailToLanding(c->userData, id, &moving);
        break;
    case TransportShipActionDocked: moving = 0; break;
    case TransportShipActionLeaving: ShipToExit(c, w, speed); break;
    case TransportShipActionLeft: w->isGhost = 1; break;
    case TransportShipActionHoldingPosition:
        c->moveToDock(c->userData, id, &moving);
        c->docked(c->userData, *c->currentWalker);
        break;
    default: w->actionState = WalkerActionDying; break;
    }
    ShipImage(c, moving);
}

enum { WarshipDamagedPercent = 15, WarshipHolding = 2 };
_Static_assert(offsetof(WalkerQueryRecord,requestEventId)==0x132 && offsetof(WalkerQueryRecord,transportState154)==0x154,
    "warship fields");

static WalkerQueryRecord *CurrentWarship(const WarshipLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void WarshipSink(WalkerQueryRecord *w)
{
    if (w->actionState != WalkerActionDying) w->waitTicks = -1;
    w->actionState = WalkerActionDying;
}

static void WarshipRouteEnd(const WarshipLive *c, WalkerQueryRecord *w)
{
    if (w->direction == Blocked) c->removeRoute(c->userData, *c->currentWalker);
    else if (w->direction == Lost) WarshipSink(w);
}

static void WarshipImage(const WarshipLive *c, int32_t moving)
{
    WalkerQueryRecord *w;
    int32_t direction, frame;
    c->refreshRoute(c->userData, *c->currentWalker);
    w = CurrentWarship(c);
    direction = (int8_t)w->direction >= 8 ? (int8_t)w->previousDirection : (int8_t)w->direction;
    direction -= *c->orientation;
    if (direction < 0) direction += 8;
    if (w->actionState == WalkerActionDying) {
        if (w->waitTicks < SinkFrames) {
            w->imageId = *c->sinkImage + w->waitTicks / 3 + direction / 8;
        } else {
            frame = w->waitTicks - SinkFrames;
            if (frame > WreckFrames) frame = WreckFrames;
            w->imageId = *c->wreckImage + frame;
        }
    } else if (moving && w->transportState154 != WarshipHolding) {
        w->imageId = *c->sailImage + w->animationFrame / 3 * 8 + direction;
    } else {
        w->imageId = *c->idleImage + direction;
    }
    if (*c->selectedWarship == *c->currentWalker && *c->selectedWarshipActive)
        w->cartImageId = *c->markerImage + w->animationFrame * 8 / 12;
}

void WalkerWarshipActionLive(const WarshipLive *c)
{
    int32_t moving = 1, speed, dock, percent, id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    BuildingTypeRecord *b;
    ScenarioPlayerRuntime *player;
    if (w->requestEventId >= 0) {
        if (w->actionState == WarshipActionLeft) {
            w->isGhost = 1;
            return;
        }
        if (w->actionState != WarshipActionLeaving) {
            c->removeRoute(c->userData, id);
            w = CurrentWarship(c);
            w->roamLength = 0;
            w->progressOnTile = 0;
            w->actionState = WarshipActionLeaving;
        }
    }
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    player = (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
    player->soldiers += 1;
    dock = w->buildingId;
    if (dock) {
        b = &c->buildings[dock];
        c->waterTileNextTo(c->userData, b->x, b->y, b->size);
        w = CurrentWarship(c);
        b->runtimeValueB4 = (int16_t)(*c->resultX == w->x && *c->resultY == w->y ? *c->currentWalker : 0);
    }
    w->isGhost = 0;
    w->isBoat = 1;
    w->cartImageId = 0;
    if (++w->animationFrame >= ShipFrames) w->animationFrame = 0;
    if (c->buildings[dock].state != BuildingStateInUse) WarshipSink(w);
    if (w->hitPoints <= 0) WarshipSink(w);
    percent = c->scaleToPercent(c->userData, w->hitPoints, w->maximumHitPoints);
    w = CurrentWarship(c);
    if (w->actionState != WarshipActionReturningToDock && w->actionState != WarshipActionDocked && w->actionState != WalkerActionDying &&
        percent <= WarshipDamagedPercent && percent > 0)
        c->assignDock(c->userData, *c->currentWalker);
    w = CurrentWarship(c);
    id = *c->currentWalker;
    switch (w->actionState) {
    case WalkerActionDying: c->sink(c->userData, id); break;
    case WarshipActionWaitingAtWharf:
        c->waitAtWharf(c->userData, id, &moving);
        c->fireAtEnemy(c->userData, *c->currentWalker);
        break;
    case WarshipActionMovingToAttack: c->moveToAttack(c->userData, id, &moving); break;
    case WarshipActionHunting: case WarshipActionPatrolling: c->patrol(c->userData, id, &moving); break;
    case WarshipActionSailing:
        c->sailToDestination(c->userData, id, &moving);
        c->fireAtEnemy(c->userData, *c->currentWalker);
        break;
    case WarshipActionEvading:
        c->evade(c->userData, id, &moving);
        c->fireAtEnemy(c->userData, *c->currentWalker);
        break;
    case WarshipActionReturningToDock: c->returnToDock(c->userData, id, &moving); break;
    case WarshipActionDocked: moving = 0; break;
    case WarshipActionLeaving:
        w->destinationX = *c->exitPointX;
        w->destinationY = *c->exitPointY;
        c->moveTicks(c->userData, id, speed);
        w = CurrentWarship(c);
        if (w->direction == Arrived) {
            w->actionState = WarshipActionLeft;
            c->removeRoute(c->userData, *c->currentWalker);
        } else {
            WarshipRouteEnd(c, w);
        }
        break;
    case WarshipActionLeft: w->isGhost = 1; break;
    case WarshipActionReturning:
        w->isGhost = 0;
        w->waitTicks = 0;
        c->moveTicks(c->userData, id, speed);
        if (CurrentWarship(c)->direction != Arrived) break;
        c->moveTicks(c->userData, *c->currentWalker, speed);
        w = CurrentWarship(c);
        if (w->direction == Arrived) w->actionState = WarshipActionWaitingAtWharf;
        else WarshipRouteEnd(c, w);
        break;
    case WarshipActionHoldingPosition:
        c->sailToDestination(c->userData, id, &moving);
        c->fireAtEnemy(c->userData, *c->currentWalker);
        c->faceEnemy(c->userData, *c->currentWalker);
        break;
    case WarshipActionAttackingShip: c->attackShip(c->userData, id, &moving); break;
    default: WarshipSink(w); break;
    }
    WarshipImage(c, moving);
}

enum { FerryCapacity = 4, FerryPatience = 100,
    DockAbandoned = 2, };
_Static_assert(offsetof(WalkerQueryRecord,ferryPathId)==0x11c && offsetof(BuildingTypeRecord,linkedFerryBuildingId)==0xc4 &&
    offsetof(BuildingTypeRecord,ferryQueueId)==0xca && offsetof(BuildingTypeRecord,numWorkers)==0x40 &&
    offsetof(WalkerQueryRecord,sourceX)==0x2c, "ferry fields");

static WalkerQueryRecord *Ferry(const FerryLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int32_t FerryLoadCount(const FerryLive *c, const FerryQueueRecord *q)
{
    return c->queueSize(c->userData, q) < FerryCapacity ? c->queueSize(c->userData, q) : FerryCapacity;
}

static void FerrySink(const FerryLive *c, WalkerQueryRecord *w, int32_t action, int32_t path)
{
    if (action != WalkerActionDying) w->waitTicks = -1;
    w->actionState = WalkerActionDying;
    c->paths[path].active = 0;
}

static int32_t DocksAbandoned(const BuildingTypeRecord *a, const BuildingTypeRecord *b)
{
    return a->state == DockAbandoned && b->state == DockAbandoned;
}

static void FerryAfterCrossing(WalkerQueryRecord *w, int32_t arrivedAction)
{
    if (w->direction == Arrived) w->actionState = (uint8_t)arrivedAction;
    else if (w->direction == Blocked || w->direction == Lost) w->actionState = FerryActionIdle;
}

static void FerryLoadHome(const FerryLive *c, WalkerQueryRecord *w, int32_t homeId, int32_t farId,
    const BuildingTypeRecord *far, int32_t homeQueue, int32_t leader)
{
    const FerryQueueRecord *q = &c->ferryQueues[homeQueue];
    int32_t board;
    board = c->walkers[leader].actionState == FerryActionToFarDock;
    if (c->queueSize(c->userData, q) != 0) {
        w = Ferry(c);
        if (++w->waitTicks > FerryPatience || c->queueSize(c->userData, q) >= FerryCapacity) board = 1;
    }
    if (!board) return;
    c->boardPassengers(c->userData, *c->currentWalker, homeId, FerryLoadCount(c, q));
    w = Ferry(c);
    w->criminalTargetId = (int16_t)farId;
    c->waterTileNextTo(c->userData, far->x, far->y, far->size);
    w = Ferry(c);
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    w->sourceX = w->x;
    w->sourceY = w->y;
    w->actionState = FerryActionToFarDock;
    w->waitTicks = 0;
}

static void FerryImage(const FerryLive *c, int32_t path)
{
    WalkerQueryRecord *w = Ferry(c);
    int32_t direction = (int8_t)w->direction >= 8 ? (int8_t)w->previousDirection : (int8_t)w->direction;
    int32_t i, frame, swept;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) *c->imageDirection = direction + 8;
    if (w->actionState == WalkerActionDying) {
        int32_t *child = c->paths[path].childWalkerIds;
        w->state = WalkerStateDead;
        c->corpseTick(c->userData, *c->currentWalker);
        for (i = 0; i < c->passengerCount(c->userData, *c->currentWalker); ++i, ++child) {
            if (*child > 0) {
                int32_t passenger = *child;
                *child = -1;
                c->corpseTick(c->userData, passenger);
            }
        }
    }
    w = Ferry(c);
    if (w->actionState == WalkerActionDying) {
        if (w->waitTicks < SinkFrames) {
            swept = (uint8_t)c->sweepHasPassed(c->userData, w->x, w->y);
            w = Ferry(c);
            w->imageId = (swept ? *c->sweptSinkImage : *c->sinkImage) + w->waitTicks / 3 + *c->imageDirection / 8;
        } else {
            frame = w->waitTicks - SinkFrames;
            if (frame > WreckFrames) frame = WreckFrames;
            w->imageId = *c->wreckImage + frame;
        }
    } else if (w->actionState > FerryActionIdle && w->actionState <= FerryActionToHomeDock) {
        swept = (uint8_t)c->sweepHasPassed(c->userData, w->x, w->y);
        w = Ferry(c);
        w->imageId = (swept ? *c->sweptSailImage : *c->sailImage) + w->animationFrame / 3 * 8 + *c->imageDirection;
    } else {
        swept = (uint8_t)c->sweepHasPassed(c->userData, w->x, w->y);
        Ferry(c)->imageId = (swept ? *c->sweptIdleImage : *c->idleImage) + *c->imageDirection;
    }
}

void WalkerFerryActionLive(const FerryLive *c)
{
    WalkerQueryRecord *w = Ferry(c);
    int32_t homeId, farId, homeQueue, farQueue, leader, waitLimit, path, action;
    const BuildingTypeRecord *home, *far;
    w->isBoat = 1;
    homeId = w->buildingId;
    home = &c->buildings[homeId];
    farId = home->linkedFerryBuildingId;
    homeQueue = home->ferryQueueId;
    far = &c->buildings[farId];
    leader = far->walkerId;
    farQueue = far->ferryQueueId;
    waitLimit = (100 - c->scaleToPercent(c->userData, home->numWorkers,
        c->laborModels[home->buildingType * 10])) / 10;
    w = Ferry(c);
    path = w->ferryPathId;
    if (++w->animationFrame >= ShipFrames) w->animationFrame = 0;
    action = w->actionState;
    switch (action) {
    case WalkerActionDying: w->state = WalkerStateDead; break;
    case FerryActionIdle:
        w->actionState = c->passengerCount(c->userData, *c->currentWalker) > 0 ? FerryActionToFarDock : FerryActionToHomeDock;
        w = Ferry(c);
        if (DocksAbandoned(home, far) || home->numWorkers == 0 || far->numWorkers == 0)
            FerrySink(c, w, w->actionState, path);
        break;
    case FerryActionToFarDock:
        c->waitSchedule(c->userData, *c->currentWalker, waitLimit);
        if (DocksAbandoned(home, far)) FerrySink(c, Ferry(c), Ferry(c)->actionState, path);
        else FerryAfterCrossing(Ferry(c), FerryActionUnloadingFar);
        break;
    case FerryActionToHomeDock:
        c->waitSchedule(c->userData, *c->currentWalker, waitLimit);
        if (DocksAbandoned(home, far)) FerrySink(c, Ferry(c), Ferry(c)->actionState, path);
        else FerryAfterCrossing(Ferry(c), FerryActionUnloadingHome);
        break;
    case FerryActionLoading:
        if (farId <= 0 || home->state == DockAbandoned || far->state == DockAbandoned ||
            home->numWorkers == 0 || far->numWorkers == 0)
            FerrySink(c, w, action, path);
        else
            FerryLoadHome(c, w, homeId, farId, far, homeQueue, leader);
        break;
    case FerryActionUnloadingHome:
        c->unload(c->userData, *c->currentWalker, homeId);
        Ferry(c)->actionState = FerryActionLoading;
        break;
    case FerryActionLoadingFar: {
        const FerryQueueRecord *q = &c->ferryQueues[farQueue];
        if (c->queueSize(c->userData, q) != 0)
            c->boardPassengers(c->userData, *c->currentWalker, farId, FerryLoadCount(c, q));
        w = Ferry(c);
        w->criminalTargetId = w->buildingId;
        w->actionState = FerryActionToHomeDock;
        w->waitTicks = 0;
        w->destinationX = w->sourceX;
        w->destinationY = w->sourceY;
        break;
    }
    case FerryActionUnloadingFar:
        c->unload(c->userData, *c->currentWalker, farId);
        Ferry(c)->actionState = FerryActionLoadingFar;
        break;
    default: break;
    }
    FerryImage(c, path);
}
