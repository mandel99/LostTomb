#include "walker/TraderLive.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "commerce/ResourceIds.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,entertainmentBuildingId)==0x5e &&
    offsetof(WalkerQueryRecord,isGhost)==0x65 && offsetof(WalkerQueryRecord,reserved06e)==0x6e &&
    offsetof(WalkerQueryRecord,terrainUsage)==0x72 &&
    offsetof(WalkerQueryRecord,destinationPayload074)==0x74 &&
    offsetof(WalkerQueryRecord,transportState154)==0x154 &&
    offsetof(WalkerQueryRecord,cartImageId)==0x180 &&
    offsetof(BuildingTypeRecord,roadAccessX)==0x26 &&
    offsetof(BuildingTypeRecord,numWorkers)==0x40, "trader layout");

enum {  
    RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    TraderStride = 106, TraderRoute = 4,
    /* caravan, type 19 */
    CaravanGroup = 597, CaravanCorpseGroup = 598, /* 0x00F56E5C, 0x00F56E64 */
    /* native trader, type 58 */
    NativeGroup = 82, NativeCorpseGroup = 83, NativeCartGroup = 53 /* 0x00F55E44, 0x00F55E4C, 0x00F55D5C */ };

static WalkerQueryRecord *Current(const TraderWalkerLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int32_t WalkSpeed(const TraderWalkerLive *c, const WalkerQueryRecord *w)
{
    return WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
}

static void LeaveCity(const TraderWalkerLive *c, WalkerQueryRecord *w)
{
    const ScenarioPlayerRuntime *player = (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
    w->destinationX = player->kingdomExitX;
    w->destinationY = player->kingdomExitY;
}

static void CountTraded(const TraderWalkerLive *c, int32_t trader, int32_t resource)
{
    ++c->routeTraded[resource + c->traders[trader * TraderStride + TraderRoute] * 36];
}

static void GoToFoundYard(const TraderWalkerLive *c, WalkerQueryRecord *w,
    int32_t yard, uint8_t state)
{
    w->entertainmentBuildingId = (int16_t)yard;
    w->actionState = state;
    w->waitTicks = 0;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
}

static int32_t ImageDirection(const TraderWalkerLive *c, const WalkerQueryRecord *w)
{
    int32_t dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;

    dir -= *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    return dir;
}

static void CaravanWait(const TraderWalkerLive *c, int32_t id)
{
    WalkerQueryRecord *w = Current(c);

    if (++w->waitTicks > 20) {
        const int32_t yard = c->yardSearch(c->userData, id, w->x, w->y, w->reserved06e[0], 0);
        w = Current(c);
        if (yard != 0) {
            w->entertainmentBuildingId = (int16_t)yard;
            w->actionState = TradeCaravanActionToYard;
            w->waitTicks = 0;
            w->destinationX = c->buildings[yard].roadAccessX;
            w->destinationY = c->buildings[yard].roadAccessY;
        } else {
            w->actionState = TradeCaravanActionLeaving;
            w->waitTicks = 0;
            LeaveCity(c, w);
        }
    } else {
        w->isGhost = 1;
    }
    w->animationFrame = 0;
}

static void CaravanToYard(const TraderWalkerLive *c, int32_t id, int32_t speed)
{
    WalkerQueryRecord *w;
    const BuildingTypeRecord *yard;

    c->move(c->userData, id, speed);
    w = Current(c);
    if (w->direction == RouteReached) {
        w->actionState = TradeCaravanActionTrading;
    } else if (w->direction == RouteFinished) {
        c->detachSlot(c->userData, id);
    } else if (w->direction == RouteLost) {
        if (++w->transportState154 >= 100) {
            w->state = WalkerStateDead;
            w->isGhost = 1;
        }
    } else {
        w->transportState154 = 0;
    }
    w = Current(c);
    yard = &c->buildings[w->entertainmentBuildingId];
    if (yard->state != BuildingStateInUse || yard->numWorkers == 0) {
        c->detachSlot(c->userData, id);
        w = Current(c);
        w->actionState = TradeCaravanActionWaiting;
        w->waitTicks = 20;
    }
}

static void CaravanTrade(const TraderWalkerLive *c, int32_t id)
{
    WalkerQueryRecord *w = Current(c);

    if (++w->waitTicks > 10) {
        int32_t failed = 0, resource = ResourceNone;
        w->waitTicks = 0;
        if (c->storageCanExport(c->userData, id, w->owner, w->entertainmentBuildingId,
                w->reserved06e[0]) != 0) {
            w = Current(c);
            resource = c->tradeExport(c->userData, w->owner, w->entertainmentBuildingId,
                w->reserved06e[0]);
        }
        if (resource != ResourceNone) {
            CountTraded(c, Current(c)->reserved06e[0], resource);
            c->recordBought(c->userData, id, resource);
            ++Current(c)->reserved06e[1];
        } else {
            failed = 1;
        }
        w = Current(c);
        resource = ResourceNone;
        if (c->storageCanImport(c->userData, id, w->owner, w->entertainmentBuildingId,
                w->reserved06e[0]) != 0) {
            w = Current(c);
            resource = c->tradeImport(c->userData, w->owner, w->entertainmentBuildingId,
                w->reserved06e[0]);
        }
        if (resource != ResourceNone) {
            CountTraded(c, Current(c)->reserved06e[0], resource);
            c->recordSold(c->userData, id, resource);
            ++Current(c)->destinationPayload074;
        } else {
            ++failed;
        }
        if (failed == 2) {
            int32_t yard;
            w = Current(c);
            yard = c->yardSearch(c->userData, id, w->x, w->y, w->reserved06e[0], -1);
            w = Current(c);
            if (yard != 0) {
                GoToFoundYard(c, w, yard, TradeCaravanActionToYard);
            } else {
                w->actionState = TradeCaravanActionLeaving;
                w->waitTicks = 0;
                LeaveCity(c, w);
            }
        }
    }
    Current(c)->animationFrame = 0;
}

void WalkerTradeCaravanActionLive(const TraderWalkerLive *c) /* 0x00491420 */
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Current(c);
    const int32_t speed = WalkSpeed(c, w);
    int32_t dir;

    w->isGhost = 0;
    w->terrainUsage = TerrainUsagePreferRoads;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case TradeCaravanActionWaiting:
        CaravanWait(c, id);
        break;
    case TradeCaravanActionToYard:
        CaravanToYard(c, id, speed);
        break;
    case TradeCaravanActionTrading:
        CaravanTrade(c, id);
        break;
    case TradeCaravanActionLeaving:
        c->move(c->userData, id, speed);
        w = Current(c);
        if (w->direction == RouteReached) {
            w->actionState = TradeCaravanActionWaiting;
            w->state = WalkerStateDead;
        } else if (w->direction == RouteFinished) {
            c->detachSlot(c->userData, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerStateDead;
        }
        break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        w->imageId = c->imageGroups[CaravanGroup][0] + *c->imageDirection + 1;
        if (++w->waitTicks > 100) {
            w->waitTicks = 0;
            if (c->queuedForFerry(c->userData, id) == 0) Current(c)->actionState = TradeCaravanActionWaiting;
        }
        break;
    case WalkerActionOnFerry:
        w->imageId = 0;
        break;
    default:
        w->actionState = TradeCaravanActionWaiting;
        break;
    }
    w = Current(c);
    dir = ImageDirection(c, w);
    if (w->actionState == WalkerActionDying) {
        w->imageId = c->imageGroups[CaravanCorpseGroup][0] + c->corpseOffsets[w->waitTicks / 2];
        return;
    }
    w->imageId = c->imageGroups[CaravanGroup][0] + w->animationFrame * 8 + dir;
}

static void NativeSearch(const TraderWalkerLive *c, int32_t id)
{
    WalkerQueryRecord *w = Current(c);

    w->isGhost = 1;
    if (++w->waitTicks > 10) {
        int32_t yard;
        w->waitTicks = 0;
        yard = c->yardSearch(c->userData, id, w->x, w->y, 0, -1);
        w = Current(c);
        if (yard != 0) GoToFoundYard(c, w, yard, NativeTraderActionToYard);
        else w->state = WalkerStateDead;
    }
    w->animationFrame = 0;
}

static void NativeTrade(const TraderWalkerLive *c, int32_t id)
{
    WalkerQueryRecord *w = Current(c);

    if (++w->waitTicks > 10) {
        w->waitTicks = 0;
        if (c->storageCanExport(c->userData, id, w->owner, w->entertainmentBuildingId, 0) != 0) {
            int32_t resource;
            w = Current(c);
            resource = c->tradeExport(c->userData, w->owner, w->entertainmentBuildingId, 0);
            c->recordBought(c->userData, id, resource);
            w = Current(c);
            w->reserved06e[1] = (uint8_t)(w->reserved06e[1] + 3);
        } else {
            int32_t yard;
            w = Current(c);
            yard = c->yardSearch(c->userData, id, w->x, w->y, 0, -1);
            w = Current(c);
            if (yard != 0) {
                GoToFoundYard(c, w, yard, NativeTraderActionToYard);
            } else {
                w->actionState = NativeTraderActionReturning;
                w->waitTicks = 0;
                w->destinationX = w->sourceX;
                w->destinationY = w->sourceY;
            }
        }
    }
    w->animationFrame = 0;
}

void WalkerNativeTraderActionLive(const TraderWalkerLive *c) /* 0x0049A150 */
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Current(c);
    const int32_t speed = WalkSpeed(c, w);
    int32_t dir, cart;

    w->isGhost = 0;
    w->terrainUsage = TerrainUsageAny;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case NativeTraderActionSearching:
        NativeSearch(c, id);
        break;
    case NativeTraderActionToYard:
        c->move(c->userData, id, speed);
        w = Current(c);
        if (w->direction == RouteReached) {
            w->actionState = NativeTraderActionTrading;
        } else if (w->direction == RouteFinished) {
            c->detachSlot(c->userData, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerStateDead;
            w->isGhost = 1;
        }
        w = Current(c);
        if (c->buildings[w->entertainmentBuildingId].state != BuildingStateInUse) w->state = WalkerStateDead;
        break;
    case NativeTraderActionTrading:
        NativeTrade(c, id);
        break;
    case NativeTraderActionReturning:
        c->move(c->userData, id, speed);
        w = Current(c);
        if (w->direction == RouteReached) w->state = WalkerStateDead;
        else if (w->direction == RouteFinished) c->detachSlot(c->userData, id);
        else if (w->direction == RouteLost) w->state = WalkerStateDead;
        break;
    default:
        w->actionState = NativeTraderActionSearching;
        break;
    }
    w = Current(c);
    dir = ImageDirection(c, w);
    if (w->actionState == WalkerActionDying) {
        w->imageId = c->imageGroups[NativeCorpseGroup][0] + c->corpseOffsets[w->waitTicks / 2];
        w->cartImageId = 0;
    } else {
        w->imageId = c->imageGroups[NativeGroup][0] + w->animationFrame * 8 + dir;
    }
    cart = c->imageGroups[NativeCartGroup][0] + w->resourceId * 8 + 8;
    w->cartImageId = cart;
    if (cart != 0) {
        w->cartImageId = cart + dir;
        w->cartOffsetX = c->cartOffsets[dir][0];
        w->cartOffsetY = c->cartOffsets[dir][1];
    }
}

/* ---- trade ship, type 20 ---- */

_Static_assert(offsetof(WalkerQueryRecord,dockWaitTicks)==0x7b &&
    offsetof(WalkerQueryRecord,isBoat)==0x76 && offsetof(WalkerQueryRecord,reserved07a)==0x7a &&
    offsetof(BuildingTypeRecord,runtimeValueB4)==0xb4 &&
    offsetof(BuildingTypeRecord,industryOrientation)==0xaa &&
    offsetof(BuildingTypeRecord,runtimeValueA7)==0xa7 &&
    offsetof(BuildingTypeRecord,farmProgress)==0x54, "trade ship layout");

enum { BlockedShipMessage = 0x72, DockSlots = 10,
    ShipMoveGroup = 162, ShipCorpseGroup = 163, ShipIdleGroup = 164,       /* 0x00F560C4..D4 */
    ShipSweptMoveGroup = 708, ShipSweptCorpseGroup = 709, ShipSweptIdleGroup = 710, /* 0x00F571D4..E4 */
    ShipSunkGroup = 588 /* 0x00F56E14 */ };

static WalkerQueryRecord *Ship(const TradeShipLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static void ShipToResult(const TradeShipLive *c, WalkerQueryRecord *w)
{
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
}

static void ShipExit(const TradeShipLive *c, WalkerQueryRecord *w)
{
    w->actionState = TradeShipActionLeaving;
    w->waitTicks = 0;
    w->destinationX = *c->riverExitX;
    w->destinationY = *c->riverExitY;
}

/* Claims a free dock, else a waiting position; 0 when neither was found. */
static int ShipClaimDock(const TradeShipLive *c, int32_t id)
{
    const int32_t dock = c->claimDock(c->userData, id);
    WalkerQueryRecord *w;

    if (dock == 0) return 0;
    c->waterNextTo(c->userData, c->buildings[dock].x, c->buildings[dock].y, c->buildings[dock].size);
    w = Ship(c);
    w->entertainmentBuildingId = (int16_t)dock;
    w->actionState = TradeShipActionToDock;
    ShipToResult(c, w);
    return 1;
}

/* Queues the ship again by its dock registry slot; returns 1 when it leaves. */
static int ShipRequeue(const TradeShipLive *c, int32_t id, int32_t dock)
{
    const uint8_t slot = (uint8_t)(c->dockIndex(c->userData, dock) + 1);
    WalkerQueryRecord *w = Ship(c);

    (void)id;
    w->reserved07a = slot;
    if (slot < DockSlots) {
        w->actionState = TradeShipActionWaiting;
        w->waitTicks = 0;
        return 0;
    }
    ShipExit(c, w);
    return 1;
}

static void ShipWait(const TradeShipLive *c, int32_t id)
{
    WalkerQueryRecord *w = Ship(c);

    w->isGhost = 0;
    if (++w->waitTicks > 20) {
        if (!ShipClaimDock(c, id)) {
            if (c->waitingPosition(c->userData, id) != 0) {
                w = Ship(c);
                w->actionState = TradeShipActionToWaitingPoint;
                ShipToResult(c, w);
            } else {
                ShipExit(c, Ship(c));
            }
        }
        Ship(c)->waitTicks = 0;
    }
    Ship(c)->animationFrame = 0;
}

static void ShipWaiting(const TradeShipLive *c, int32_t id)
{
    WalkerQueryRecord *w = Ship(c);

    if (++w->waitTicks > 40) {
        if (!ShipClaimDock(c, id)) {
            w = Ship(c);
            if (c->walkerHeads[w->gridOffset] != id && c->waitingPosition(c->userData, id) != 0) {
                w = Ship(c);
                w->actionState = TradeShipActionToWaitingPoint;
                ShipToResult(c, w);
            }
        }
        Ship(c)->waitTicks = 0;
    }
    Ship(c)->animationFrame = 0;
}

static void ShipMoved(const TradeShipLive *c, int32_t id, int32_t speed)
{
    c->move(c->userData, id, speed);
    Ship(c)->highLayer077 = 0;
}

static void ShipRouteEnd(const TradeShipLive *c, int32_t id)
{
    WalkerQueryRecord *w = Ship(c);

    if (w->direction == RouteFinished) c->detachSlot(c->userData, id);
    else if (w->direction == RouteLost) w->state = WalkerStateDead;
}

static void ShipToDock(const TradeShipLive *c, int32_t id, int32_t speed)
{
    WalkerQueryRecord *w;
    int32_t dock;

    ShipMoved(c, id, speed);
    w = Ship(c);
    if (w->direction == RouteReached) {
        w->actionState = TradeShipActionDocked;
    } else if (w->direction == RouteFinished) {
        c->detachSlot(c->userData, id);
    } else if (w->direction == RouteLost) {
        w->state = WalkerStateDead;
        if (*c->blockedMessages == 0) {
            *c->eventPopup = 1;
            c->postMessage(c->userData, BlockedShipMessage);
            ++*c->blockedMessages;
        }
    }
    dock = Ship(c)->entertainmentBuildingId;
    if (c->buildings[dock].state != BuildingStateInUse) (void)ShipRequeue(c, id, dock);
}

static void ShipDocked(const TradeShipLive *c, int32_t id)
{
    const int32_t dock = Ship(c)->entertainmentBuildingId;
    WalkerQueryRecord *w;

    if (c->assignmentInvalid(c->userData, id) != 0) {
        const uint8_t slot = (uint8_t)(c->dockIndex(c->userData, dock) + 1);
        w = Ship(c);
        w->reserved07a = slot;
        w->dockWaitTicks = 0;
        if (slot < DockSlots) {
            w->actionState = TradeShipActionWaiting;
            w->waitTicks = 0;
        } else {
            ShipExit(c, w);
            c->buildings[dock].runtimeValueB4 = 0;
        }
    } else if (c->canLeaveDock(c->userData, id) != 0) {
        c->buildings[dock].farmProgress = 0;
        c->buildings[dock].runtimeValueA7 = 0;
        Ship(c)->dockWaitTicks = 0;
        if (ShipRequeue(c, id, dock)) c->buildings[dock].runtimeValueB4 = 0;
    }
    w = Ship(c);
    switch (c->buildings[dock].industryOrientation) {
    case 0: w->direction = WalkerDirectionRight; break;
    case 1: w->direction = WalkerDirectionBottom; break;
    case 2: w->direction = WalkerDirectionLeft; break;
    default: w->direction = WalkerDirectionTop; break;
    }
    *c->blockedMessages = 0;
    w->animationFrame = 0;
}

void WalkerTradeShipActionLive(const TradeShipLive *c) /* 0x00491A90 */
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Ship(c);
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    const int32_t dock = w->entertainmentBuildingId;
    int moving = 1, swept;
    int32_t dir;

    if (dock != 0 && c->buildings[dock].runtimeValueB4 == id) {
        BuildingTypeRecord *b = &c->buildings[dock];
        c->waterNextTo(c->userData, b->x, b->y, b->size);
        w = Ship(c);
        b->runtimeValueB4 = *c->resultX == w->destinationX && *c->resultY == w->destinationY ?
            (int16_t)id : 0;
    }
    w->isGhost = 0;
    w->isBoat = 1;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case TradeShipActionWaiting:
        moving = 0;
        ShipWait(c, id);
        break;
    case TradeShipActionToWaitingPoint:
        ShipMoved(c, id, speed);
        if (Ship(c)->direction == RouteReached) Ship(c)->actionState = TradeShipActionAtWaitingPoint;
        else ShipRouteEnd(c, id);
        break;
    case TradeShipActionAtWaitingPoint:
        moving = 0;
        ShipWaiting(c, id);
        break;
    case TradeShipActionToDock:
        ShipToDock(c, id, speed);
        break;
    case TradeShipActionDocked:
        moving = 0;
        ShipDocked(c, id);
        break;
    case TradeShipActionLeaving:
        ShipMoved(c, id, speed);
        w = Ship(c);
        if (w->direction == RouteReached) {
            w->actionState = TradeShipActionWaiting;
            w->state = WalkerStateDead;
        } else {
            ShipRouteEnd(c, id);
        }
        break;
    default:
        w->actionState = TradeShipActionWaiting;
        moving = 0;
        break;
    }
    w = Ship(c);
    dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;
    dir -= *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir + 8;
    if (w->actionState == WalkerActionDying) {
        if (w->waitTicks < 33) {
            swept = (uint8_t)c->sweepPassed(c->userData, w->x, w->y) != 0;
            w = Ship(c);
            w->imageId = c->imageGroups[swept ? ShipSweptCorpseGroup : ShipCorpseGroup][0] +
                w->waitTicks / 3 + *c->imageDirection / 8;
        } else {
            int32_t sunk = w->waitTicks - 33;
            if (sunk >= 23) sunk = 22;
            w->imageId = c->imageGroups[ShipSunkGroup][0] + sunk;
        }
        return;
    }
    swept = (uint8_t)c->sweepPassed(c->userData, w->x, w->y) != 0;
    w = Ship(c);
    if (moving) {
        w->imageId = c->imageGroups[swept ? ShipSweptMoveGroup : ShipMoveGroup][0] +
            w->animationFrame / 3 * 8 + *c->imageDirection;
    } else {
        w->imageId = c->imageGroups[swept ? ShipSweptIdleGroup : ShipIdleGroup][0] + *c->imageDirection;
    }
}

/* ---- dock pusher, type 38 ---- */

_Static_assert(offsetof(BuildingTypeRecord,dockWalkerIds)==0xae &&
    offsetof(BuildingTypeRecord,buildingType)==0x10 &&
    offsetof(WalkerQueryRecord,buildingId)==0x5a, "dock pusher layout");

enum {   DockUpgraded = 0x4c,
    DockRiver = 0xc0, StorageYardType = 0x48, StorageYardSpaceType = 0xc1, Navigable = 0x40,
    DockGroup = 165, DockCorpseGroup = 166 /* 0x00F560DC, 0x00F560E4 */ };

static WalkerQueryRecord *Pusher(const DockPusherLive *c)
{
    return &c->walkers[*c->currentWalker];
}

static int DockHeavyCart(uint8_t resource)
{
    return resource == Bricks || resource == PlainStone || resource == Limestone || resource == Granite ||
        resource == Sandstone || resource == Marble;
}

static int32_t PusherShipCity(const DockPusherLive *c, int32_t Ship)
{
    return Ship != 0 ? c->walkers[Ship].reserved06e[0] : 0;
}

static void PusherReturn(WalkerQueryRecord *w)
{
    w->actionState = DockerActionReturning;
    w->waitTicks = 0;
    w->destinationX = w->sourceX;
    w->destinationY = w->sourceY;
}

static void PusherMoved(const DockPusherLive *c, int32_t id, int32_t speed)
{
    c->cartImage(c->userData, id);
    c->move(c->userData, id, speed);
}

static void PusherTargetCheck(const DockPusherLive *c)
{
    WalkerQueryRecord *w = Pusher(c);
    if (c->buildings[w->entertainmentBuildingId].state != BuildingStateInUse) w->state = WalkerStateDead;
}

static void PusherWaitUnload(const DockPusherLive *c, int32_t id, BuildingTypeRecord *dock)
{
    WalkerQueryRecord *w = Pusher(c);

    w->cartImageId = 0;
    w->animationFrame = 0;
    if (dock->farmProgress <= 0) {
        dock->farmProgress = (int16_t)id;
        w->waitTicks = 0;
    }
    if (dock->farmProgress == id) {
        ++w->waitTicks;
        dock->runtimeValueA7 = 120;
        if (w->waitTicks < 80) return;
        w->actionState = DockerActionToImportYard;
        w->waitTicks = 0;
        c->cartImage(c->userData, id);
        dock->farmProgress = 0;
    } else {
        int found = 0;
        for (int k = 0; k < 3; ++k) {
            const int32_t other = dock->dockWalkerIds[k];
            const WalkerQueryRecord *o;
            if (other == 0) continue;
            o = &c->walkers[other];
            if (o->state == BuildingStateInUse && (o->actionState == DockerActionWaitingToUnload ||
                    o->actionState == DockerActionWaitingToLoad) && dock->farmProgress == other) found = 1;
        }
        if (found != 1) dock->farmProgress = 0;
    }
}

static void PusherWaitLoad(const DockPusherLive *c, int32_t id, BuildingTypeRecord *dock)
{
    WalkerQueryRecord *w;

    c->cartImage(c->userData, id);
    w = Pusher(c);
    if (dock->farmProgress <= 0) {
        dock->farmProgress = (int16_t)id;
        w->waitTicks = 0;
    }
    if (dock->farmProgress == id) {
        dock->runtimeValueA7 = 120;
        if (++w->waitTicks >= 80) {
            w->actionState = DockerActionIdle;
            w->waitTicks = 0;
            w->imageId = 0;
            w->cartImageId = 0;
            dock->farmProgress = 0;
        }
    }
    if (++w->waitTicks >= 20) {
        w->actionState = DockerActionIdle;
        w->waitTicks = 0;
    }
    w->animationFrame = 0;
}

static void PusherUnloadAtYard(const DockPusherLive *c, int32_t id, int32_t dockId,
    const BuildingTypeRecord *dock)
{
    WalkerQueryRecord *w;

    c->cartImage(c->userData, id);
    w = Pusher(c);
    if (++w->waitTicks > 10) {
        const int32_t Ship = dock->runtimeValueB4, city = PusherShipCity(c, Ship);
        const int32_t yard = w->entertainmentBuildingId;
        const int16_t type = c->buildings[yard].buildingType;
        if ((type == StorageYardType || type == StorageYardSpaceType) &&
                c->buyIntoYard(c->userData, yard, w->resourceId, city, Ship) != 0) {
            w = Pusher(c);
            PusherReturn(w);
            w->resourceId = 0;
            c->exportDestination(c->userData, dockId);
        } else {
            PusherReturn(Pusher(c));
        }
        Pusher(c)->waitTicks = 0;
    }
    Pusher(c)->animationFrame = 0;
}

static void PusherLoadAtYard(const DockPusherLive *c, int32_t id, int32_t dockId,
    const BuildingTypeRecord *dock)
{
    const int32_t Ship = dock->runtimeValueB4;
    int32_t city;
    WalkerQueryRecord *w;

    c->cartImage(c->userData, id);
    city = PusherShipCity(c, Ship);
    w = Pusher(c);
    if (++w->waitTicks > 10) {
        PusherReturn(w);
        w->waitTicks = 0;
        if (c->sellFromYard(c->userData, w->entertainmentBuildingId, w->resourceId, city,
                Ship) != 0) {
            Pusher(c)->actionState = DockerActionToShip;
        } else {
            c->exportDestination(c->userData, dockId);
        }
    }
    Pusher(c)->animationFrame = 0;
}

void WalkerDockPusherActionLive(const DockPusherLive *c) /* 0x00494F70 */
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Pusher(c);
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    const int32_t dockId = w->buildingId;
    BuildingTypeRecord *dock = &c->buildings[dockId];
    int32_t dir;

    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    w->isGhost = 0;
    if (dock->state != BuildingStateInUse) w->state = WalkerStateDead;
    if (dock->buildingType != Dock && dock->buildingType != DockUpgraded &&
        dock->buildingType != DockRiver) w->state = WalkerStateDead;
    if (dock->runtimeValueA7 != 0) --dock->runtimeValueA7;
    if (dock->runtimeValueB4 != 0) {
        const WalkerQueryRecord *Ship = &c->walkers[dock->runtimeValueB4];
        if (Ship->state != BuildingStateInUse || Ship->type != TradeShip || Ship->actionState == TradeShipActionLeaving)
            dock->runtimeValueB4 = 0;
    }
    w->terrainUsage = TerrainUsageRoads;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case DockerActionIdle:
        w->resourceId = 0;
        w->cartImageId = 0;
        if (c->importDestination(c->userData, dockId) == 0)
            c->exportDestination(c->userData, dockId);
        w = Pusher(c);
        w->animationFrame = 0;
        if ((c->terrain[w->gridOffset] & Navigable) == 0) w->state = WalkerStateDead;
        break;
    case DockerActionWaitingToUnload:
        PusherWaitUnload(c, id, dock);
        break;
    case DockerActionWaitingToLoad:
        PusherWaitLoad(c, id, dock);
        break;
    case DockerActionToImportYard:
        PusherMoved(c, id, speed);
        w = Pusher(c);
        if (w->direction == RouteReached) w->actionState = DockerActionUnloadingAtYard;
        else if (w->direction == RouteFinished) c->detachSlot(c->userData, id);
        else if (w->direction == RouteLost) w->state = WalkerStateDead;
        PusherTargetCheck(c);
        break;
    case DockerActionToExportYard:
        PusherMoved(c, id, speed);
        w = Pusher(c);
        if (w->direction == RouteReached) w->actionState = DockerActionLoadingAtYard;
        else if (w->direction == RouteFinished) c->detachSlot(c->userData, id);
        else if (w->direction == RouteLost) w->state = WalkerStateDead;
        PusherTargetCheck(c);
        break;
    case DockerActionToShip:
        PusherMoved(c, id, speed);
        w = Pusher(c);
        if (w->direction == RouteReached) {
            w->actionState = DockerActionWaitingToLoad;
            w->waitTicks = 0;
        } else if (w->direction == RouteFinished) {
            c->detachSlot(c->userData, id);
        } else if (w->direction == RouteLost) {
            w->state = WalkerStateDead;
        }
        PusherTargetCheck(c);
        break;
    case DockerActionUnloadingAtYard:
        PusherUnloadAtYard(c, id, dockId, dock);
        break;
    case DockerActionLoadingAtYard:
        PusherLoadAtYard(c, id, dockId, dock);
        break;
    case DockerActionReturning:
        PusherMoved(c, id, speed);
        w = Pusher(c);
        if (w->direction == RouteReached) w->actionState = DockerActionIdle;
        else if (w->direction == RouteFinished) c->detachSlot(c->userData, id);
        else if (w->direction == RouteLost) w->state = WalkerStateDead;
        break;
    case WalkerActionWaitingForFerry:
        w->imageId = c->imageGroups[DockGroup][0] + *c->imageDirection + 1;
        w->animationFrame = 0;
        c->cartImage(c->userData, id);
        w = Pusher(c);
        if (++w->waitTicks > 100) {
            w->waitTicks = 0;
            if (c->queuedForFerry(c->userData, id) == 0) Pusher(c)->actionState = DockerActionIdle;
        }
        break;
    case WalkerActionOnFerry:
        w->imageId = 0;
        if (w->cartImageId != 0) w->cartImageId = 0;
        break;
    default:
        w->actionState = DockerActionIdle;
        break;
    }
    w = Pusher(c);
    dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;
    dir -= *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    if (w->actionState == WalkerActionDying) {
        w->imageId = c->imageGroups[DockCorpseGroup][0] + c->corpseOffsets[w->waitTicks / 2];
        w->cartImageId = 0;
    } else if (w->actionState != WalkerActionOnFerry) {
        w->imageId = c->imageGroups[DockGroup][0] + w->animationFrame * 8 + dir;
    }
    if (w->cartImageId == 0) {
        w->imageId = 0; /* the pusher is drawn only with its cart (0x00495814) */
    } else {
        int32_t index = dir;
        w->cartImageId += dir;
        if (DockHeavyCart(w->resourceId)) {
            index += 4;
            if (index >= 8) index -= 8;
        }
        w->cartOffsetX = c->cartOffsets[index][0];
        w->cartOffsetY = c->cartOffsets[index][1];
    }
}
