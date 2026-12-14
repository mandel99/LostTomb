#include "walker/WarehousemanLive.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerActionIds.h"
#include "commerce/ResourceIds.h"
#include "commerce/IndustryDelivery.h"
#include "core/PercentageScale.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include "commerce/WorkshopInputIds.h"
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,entertainmentBuildingId)==0x5e &&
    offsetof(WalkerQueryRecord,destinationPayload074)==0x74 &&
    offsetof(WalkerQueryRecord,carrierStockIndex)==0x7a && offsetof(WalkerQueryRecord,reserved066)==0x66 &&
    offsetof(WalkerQueryRecord,cartOffsetX)==0x6c && offsetof(WalkerQueryRecord,cartImageId)==0x180,
    "warehouseman layout");

enum {     StorageYardPart = 0x49,
    GranaryUpgraded = 0xbf, StorageYardSpace = 0xc1,  
    RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    WalkGroup = 82, CorpseGroup = 83 /* 0x00F55E44, 0x00F55E4C */ };

static BuildingTypeRecord *Bld(const WarehousemanLive *c, int32_t id)
{
    return &c->buildings[id];
}

static const uint8_t *Policies(const WarehousemanLive *c, const BuildingTypeRecord *b)
{
    return c->slots[b->storageId].resourceState;
}

static int32_t PlayerStop(const WarehousemanLive *c, int32_t resource)
{
    return ((const ScenarioPlayerRuntime *)(const void *)c->players
        + *c->currentPlayer)->resourceStockpiled[resource];
}

static WalkerQueryRecord *Current(const WarehousemanLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* 0x0045E150: the food the getter granary wants most from the source granary,
   at most 800 and the getter's free space; removed from the source. */
int32_t GranaryTakeFoodLive(const WarehousemanLive *c, int32_t getter, int32_t source)
{
    const BuildingTypeRecord *a = Bld(c, getter), *b = Bld(c, source);
    const uint8_t *wanted = Policies(c, a), *held = Policies(c, b);
    int32_t best = 0, food = 0;

    for (int32_t r = 1; r <= 8; ++r) {
        if (wanted[r] != 2 || held[r] == 2) continue;
        if (b->granaryResourceStored[r] > best) {
            best = b->granaryResourceStored[r];
            food = r;
        }
    }
    if (best > 800) best = 800;
    if (best > a->granaryResourceStored[0]) best = a->granaryResourceStored[0];
    c->granaryRemove(c->userData, (int32_t)*c->currentPlayer, source, food, best);
    *c->pickedFood = (uint32_t)food;
    return best;
}

/* 0x0045DCC0: the fully staffed granary of `network` nearest to the walker
   that gets food `resource`, wants more of it and has over 100 free. */
int32_t GranaryGettingDestinationLive(const WarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network)
{
    int32_t index, id;

    if (*c->editorActive != 0 || resource <= 0 || resource > 8 || PlayerStop(c, resource) != 0) return 0;
    *c->candidateCount = 0;
    for (id = 1; id <= *c->highestBuilding; ++id) {
        const BuildingTypeRecord *b = Bld(c, id);
        const int16_t type = b->buildingType;
        int16_t limit;
        if (b->state != BuildingStateInUse || (type != Granary && type != GranaryUpgraded) || b->hasRoadAccess == 0 ||
                b->distanceFromEntry <= 0 || (int32_t)b->roadNetworkId != network) continue;
        if (ScaleValueToPercent(b->numWorkers, c->modelWorkers[type * 10]).value < 100) continue;
        if (Policies(c, b)[resource] != 2) continue;
        limit = c->slots[b->storageId].getAmount[resource];
        if (limit <= b->granaryResourceStored[resource] || b->granaryResourceStored[0] <= 100) continue;
        c->candidateBuildings[*c->candidateCount] = id;
        ++*c->candidateCount;
        c->candidateTiles[*c->candidateCount - 1] = *c->gridOrigin + b->x +
            b->y * 228 + 229;
    }
    if (*c->candidateCount == 0) return 0;
    index = c->nearest(c->userData, walker, c->candidateTiles, *c->candidateCount);
    if (index == 0) return 0;
    id = c->candidateBuildings[index - 1];
    *c->resultX = Bld(c, id)->x + 1;
    *c->resultY = Bld(c, id)->y + 1;
    return id;
}

/* 0x0045DE80: the granary of the getter's network holding the most reachable
   food the getter gets; under 401 units the distance counts double. The
   native passes the getter's road x as both of its coordinates. */
int32_t GranaryGettingSourceLive(const WarehousemanLive *c, int32_t getter)
{
    const BuildingTypeRecord *a = Bld(c, getter);
    const uint8_t *wanted = Policies(c, a);
    int32_t count = 0, best = 0, bestDistance = 10000;

    for (int32_t r = 1; r <= 8; ++r)
        if (wanted[r] == 2) ++count;
    if (*c->editorActive != 0 || count <= 0) return 0;
    for (int32_t i = 0; i < *c->granaryCount; ++i) {
        const int32_t id = c->granaryList[i];
        const BuildingTypeRecord *g = Bld(c, id);
        const uint8_t *held;
        int32_t stock = 0, distance;
        if (g->roadNetworkId != a->roadNetworkId) continue;
        held = Policies(c, g);
        for (int32_t r = 1; r <= 8; ++r)
            if (wanted[r] == 2 && held[r] != 2) stock += g->granaryResourceStored[r];
        if (stock <= 0) continue;
        distance = c->distance(c->userData, g->roadAccessX, g->roadAccessY, a->roadAccessX,
            a->roadAccessX, a->distanceFromEntry, g->distanceFromEntry);
        if (stock <= 400) distance += distance;
        if (distance < bestDistance) {
            bestDistance = distance;
            best = id;
        }
    }
    *c->resultY = Bld(c, best)->roadAccessY;
    *c->resultX = Bld(c, best)->roadAccessX;
    return best;
}

/* 0x0045F450: the nearest building of `network` that accepts goods and
   requests the material kind of `resource` (its subtype). */
int32_t BuildingRequestDestinationLive(const WarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network)
{
    static const int8_t kinds[33] = {
        WorkshopInputMeat, WorkshopInputNone, WorkshopInputNone, WorkshopInputNone, WorkshopInputNone, WorkshopInputNone, WorkshopInputGameMeat, WorkshopInputStraw, WorkshopInputWeapons, WorkshopInputClay, WorkshopInputBricks, WorkshopInputPottery, WorkshopInputBarley, WorkshopInputBeer, WorkshopInputFlax, WorkshopInputLinen, WorkshopInputGems, WorkshopInputNone, WorkshopInputWood, WorkshopInputGold, WorkshopInputReeds, WorkshopInputPapyrus, WorkshopInputPlainStone, WorkshopInputLimestone, WorkshopInputNone, WorkshopInputNone,
        WorkshopInputChariots, WorkshopInputCopper, WorkshopInputSandstone, WorkshopInputOil, WorkshopInputHenna, WorkshopInputPaint, WorkshopInputLamps };
    int32_t kind, count = 0, index, id;

    if (PlayerStop(c, resource) != 0 || (uint32_t)(resource - 2) > 32u) return 0;
    kind = kinds[resource - 2];
    if (kind == 0) return 0;
    *c->candidateCount = 0;
    for (id = 1; id <= *c->highestBuilding; ++id) {
        const BuildingTypeRecord *b = Bld(c, id);
        if (b->state != BuildingStateInUse || !IndustryAcceptsGoods(b->buildingType) || b->hasRoadAccess == 0 ||
                b->distanceFromEntry <= 0 || b->subtype != kind || (int32_t)b->roadNetworkId != network) continue;
        c->candidateBuildings[count] = id;
        ++count;
        c->candidateTiles[count - 1] = *c->gridOrigin + b->x + b->y * 228;
    }
    *c->candidateCount = count;
    if (count == 0) return 0;
    index = c->nearest(c->userData, walker, c->candidateTiles, count);
    if (index <= 0) return 0;
    id = c->candidateBuildings[index - 1];
    *c->resultX = Bld(c, id)->roadAccessX;
    *c->resultY = Bld(c, id)->roadAccessY;
    return id;
}

/* 0x0048CAA0: releases the destination's pending delivery, keeps the rest of
   the load and looks for the next destination. */
void WalkerWarehousemanUnloadLive(const WarehousemanLive *c, int32_t amount,
    int32_t walker, int32_t network, int32_t finish)
{
    WalkerQueryRecord *w = &c->walkers[walker];
    BuildingTypeRecord *b = Bld(c, w->entertainmentBuildingId);
    const int16_t type = b->buildingType;
    int16_t load;

    if (IndustryAcceptsGoods(type)) {
        const int32_t material = IndustryMaterialResource(b->secondaryResourceModel);
        if (type == Brickworks && (int32_t)w->resourceId == material) b->destinationPayloadTotal = (int16_t)(b->destinationPayloadTotal - 1);
        else b->destinationWalkerCount = (int16_t)(b->destinationWalkerCount - 1);
    } else if (type == Granary) {
        b->destinationWalkerCount = (int16_t)(b->destinationWalkerCount - 1);
        b->destinationPayloadTotal = (int16_t)(b->destinationPayloadTotal - (int16_t)w->destinationPayload074);
    }
    load = (int16_t)w->destinationPayload074;
    if (amount == load) {
        if ((uint8_t)finish != 0) {
            w->state = WalkerStateDead;
            w->waitTicks = 0;
            return;
        }
        w->actionState = WarehousemanActionLeave;
        w->waitTicks = 0;
        w->destinationX = w->sourceX;
        w->destinationY = w->sourceY;
        w->destinationPayload074 = 0;
        return;
    }
    w->destinationPayload074 = (uint16_t)(load - amount);
    if (c->chooseDestination(c->userData, walker, network) != 0) {
        w->actionState = WarehousemanActionDeliver;
        w->waitTicks = 0;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
    } else {
        w->actionState = WarehousemanActionIdle;
        w->reserved066[0] = 2;
        w->waitTicks = 0;
    }
}

static int HeavyCart(int32_t resource)
{
    return resource == Bricks || resource == PlainStone || resource == Limestone || resource == Granite || resource == Sandstone ||
        resource == Marble;
}

static int32_t PickupAmount(int32_t resource)
{
    return HeavyCart(resource) || resource == Weapons || resource == Chariots ? 100 : 400;
}

static void RouteEnd(const WarehousemanLive *c, WalkerQueryRecord *w)
{
    if (w->direction == RouteFinished) c->detachSlot(c->userData, *c->currentWalker);
    else if (w->direction == RouteLost) w->state = WalkerStateDead;
}

/* Moves the cart; returns the walker when its route reached the target. */
static WalkerQueryRecord *Travel(const WarehousemanLive *c, int32_t speed)
{
    WalkerQueryRecord *w;

    c->cartImage(c->userData, *c->currentWalker);
    c->move(c->userData, *c->currentWalker, speed);
    w = Current(c);
    if (w->direction == RouteReached) return w;
    RouteEnd(c, w);
    return NULL;
}

static void HeadTo(const WarehousemanLive *c, int32_t building, uint8_t action)
{
    WalkerQueryRecord *w = Current(c);

    w->entertainmentBuildingId = (int16_t)building;
    w->actionState = action;
    w->waitTicks = 0;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
}

static void HeadHome(const WarehousemanLive *c, WalkerQueryRecord *w)
{
    w->destinationX = w->sourceX;
    w->destinationY = w->sourceY;
    c->detachSlot(c->userData, *c->currentWalker);
}

/* The loading states 16 and 21 and the granary state 19 share the outcome. */
static void Loaded(const WarehousemanLive *c, WalkerQueryRecord *w, uint8_t next)
{
    if (w->destinationPayload074 == 0) {
        w->resourceId = 0;
        w->actionState = WarehousemanActionIdle;
        c->detachSlot(c->userData, *c->currentWalker);
        return;
    }
    w->resourceId = w->carrierStockIndex;
    w->actionState = next;
    w->waitTicks = 0;
    HeadHome(c, w);
}

static void Withdraw(const WarehousemanLive *c, WalkerQueryRecord *w, uint8_t next)
{
    const int32_t resource = w->carrierStockIndex, amount = PickupAmount(resource);
    const int32_t taken = c->storageWithdraw(c->userData, (int32_t)*c->currentPlayer,
        w->entertainmentBuildingId, resource, amount);

    w = Current(c);
    w->destinationPayload074 = (uint16_t)(taken == amount ? 0 : taken == 0 ? amount : amount - taken);
    Loaded(c, w, next);
}

/* State 8 of a granary walker: fetch food it gets or deliver its load. */
static void GranaryIdle(const WarehousemanLive *c, int32_t home, int32_t network)
{
    WalkerQueryRecord *w = Current(c);
    int32_t found;

    if (w->resourceId == ResourceNone) {
        found = c->gettingSource(c->userData, home);
        if (found != 0) {
            HeadTo(c, found, WarehousemanActionToGranarySource);
            return;
        }
        found = c->findSource(c->userData, home, Current(c)->carrierStockIndex, 0);
        if (found != 0) {
            HeadTo(c, found, Bld(c, found)->buildingType == StorageYard ? WarehousemanActionToYardForGranary : WarehousemanActionToGranarySource);
            return;
        }
        Current(c)->actionState = WarehousemanActionIdle;
        c->cartImage(c->userData, *c->currentWalker);
        return;
    }
    found = (int32_t)c->foodDestination(c->userData, 0, (uint32_t)*c->currentWalker, w->resourceId,
        (uint32_t)network);
    if (found == 0) found = (int32_t)c->storageDestination(c->userData, 0, (uint32_t)*c->currentWalker,
        Current(c)->resourceId, (uint32_t)network);
    if (found == 0) found = (int32_t)c->foodDestination(c->userData, 1, (uint32_t)*c->currentWalker,
        Current(c)->resourceId, (uint32_t)network);
    if (found != 0) {
        HeadTo(c, found, WarehousemanActionDeliver);
        return;
    }
    c->cartImage(c->userData, *c->currentWalker);
    w = Current(c);
    found = Policies(c, Bld(c, home))[w->resourceId];
    if (found == 3 || found == 2) {
        w->actionState = WarehousemanActionIdle;
        return;
    }
    w->entertainmentBuildingId = (int16_t)home;
    w->actionState = WarehousemanActionDeliver;
    w->waitTicks = 0;
    w->destinationX = Bld(c, home)->x;
    w->destinationY = Bld(c, home)->y;
}

/* State 8 of a yard walker; returns 0 when the walker was removed. */
static int YardIdle(const WarehousemanLive *c, int32_t home, int32_t network)
{
    WalkerQueryRecord *w = Current(c);
    int32_t found, first = 0, second = 0, firstPercent = 100, secondPercent = 100;
    int32_t firstSource = 0, secondSource = 0, resource;

    if (w->resourceId == ResourceNone) {
        c->gatheringRank(c->userData, home, &second, &first, &secondPercent, &firstPercent,
            &firstSource, &secondSource);
        resource = Bld(c, home)->storageWalkerIdB6 == *c->currentWalker && first != 0 ? first : second;
        found = c->findSource(c->userData, home, resource, 0);
        if (found == 0) {
            Current(c)->state = WalkerStateDead;
            return 0;
        }
        w = Current(c);
        w->carrierStockIndex = (uint8_t)resource;
        w->destinationPayload074 = 0;
        w->entertainmentBuildingId = (int16_t)found;
        w->actionState = Bld(c, found)->buildingType == StorageYard ? WarehousemanActionToYardSource : WarehousemanActionToGranarySource;
        w->waitTicks = 0;
        w->destinationX = (int16_t)*c->resultX;
        w->destinationY = (int16_t)*c->resultY;
        w->terrainUsage = TerrainUsagePreferRoads;
        return 1;
    }
    found = (int32_t)c->monumentDestination(c->userData, w->x, w->y, w->resourceId, (uint32_t)network);
    if (found == 0) found = (int32_t)c->industryDestination(c->userData, (uint32_t)*c->currentWalker,
        Current(c)->resourceId, (uint32_t)network);
    if (found == 0) found = (int32_t)c->foodDestination(c->userData, 0, (uint32_t)*c->currentWalker,
        Current(c)->resourceId, (uint32_t)network);
    if (found == 0) found = c->gettingDestination(c->userData, *c->currentWalker,
        Current(c)->resourceId, network);
    if (found == 0) found = (int32_t)c->storageDestination(c->userData, (uint32_t)home,
        (uint32_t)*c->currentWalker, Current(c)->resourceId, (uint32_t)network);
    if (found == 0) found = c->requestDestination(c->userData, *c->currentWalker,
        Current(c)->resourceId, network);
    if (found != 0) {
        HeadTo(c, found, WarehousemanActionDeliver);
        return 1;
    }
    c->cartImage(c->userData, *c->currentWalker);
    Current(c)->actionState = WarehousemanActionIdle;
    return 1;
}

static int Idle(const WarehousemanLive *c, int32_t id, int32_t network)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t home = w->buildingId;
    const BuildingTypeRecord *b = Bld(c, home);
    int16_t type;

    if (b->state != BuildingStateInUse || (b->walkerId != id && b->walkerId2 != id && b->storageWalkerIdB6 != id))
        w->state = WalkerStateDead;
    if (++w->waitTicks > 2) {
        type = b->buildingType;
        if (type == Granary || type == GranaryUpgraded) GranaryIdle(c, home, network);
        else if (!YardIdle(c, home, network)) return 0;
    }
    Current(c)->animationFrame = 0;
    c->cartImage(c->userData, *c->currentWalker);
    return 1;
}

static void UnloadAt(const WarehousemanLive *c, int32_t network)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t target = w->entertainmentBuildingId;
    int32_t amount;

    c->followLink(c->userData, target);
    c->cartImage(c->userData, *c->currentWalker);
    w = Current(c);
    if (++w->waitTicks > 4) {
        c->cartImage(c->userData, *c->currentWalker);
        w = Current(c);
        switch (Bld(c, target)->buildingType) {
        case Granary: case GranaryUpgraded:
            amount = c->granaryAdd(c->userData, target, w->resourceId, 0, (int16_t)w->destinationPayload074);
            break;
        case StorageYard: case StorageYardPart: case StorageYardSpace:
            amount = c->storageDeliver(c->userData, (int32_t)*c->currentPlayer, target, w->resourceId,
                (int16_t)w->destinationPayload074);
            break;
        case Recruiter:
            amount = c->recruiterAdd(c->userData, target, (int16_t)w->destinationPayload074, w->resourceId);
            break;
        default:
            amount = c->workshopAdd(c->userData, target, (int16_t)w->destinationPayload074, w->resourceId);
            break;
        }
        c->unload(c->userData, amount, *c->currentWalker, network, 0);
    }
    Current(c)->animationFrame = 0;
}

static void Image(const WarehousemanLive *c)
{
    WalkerQueryRecord *w = Current(c);
    int32_t dir = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;

    dir -= *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    if (w->actionState == WalkerActionDying) {
        w->imageId = c->imageGroups[CorpseGroup][0] + c->corpseOffsets[w->waitTicks / 2];
        w->cartImageId = 0;
    } else if (w->actionState != WalkerActionOnFerry) {
        w->imageId = c->imageGroups[WalkGroup][0] + w->animationFrame * 8 + dir;
    }
    if (w->cartImageId != 0) {
        int32_t index = dir;
        w->cartImageId += dir;
        if (HeavyCart(w->resourceId) || (w->resourceId == ResourceNone && HeavyCart(w->carrierStockIndex))) {
            index += 4;
            if (index >= 8) index -= 8;
        }
        w->cartOffsetX = c->cartOffsets[index][0];
        w->cartOffsetY = c->cartOffsets[index][1];
    }
}

void WalkerWarehousemanActionLive(const WarehousemanLive *c)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    int32_t network, home, amount;

    w->terrainUsage = TerrainUsageRoads;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    network = c->roadNetworks[w->gridOffset];
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, id);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        break;
    case WarehousemanActionIdle:
        if (!Idle(c, id, network)) return;
        break;
    case WarehousemanActionDeliver:
        if ((w = Travel(c, speed)) != NULL) w->actionState = WarehousemanActionUnloading;
        break;
    case WarehousemanActionUnloading:
        UnloadAt(c, network);
        break;
    case WarehousemanActionLeave:
        c->cartImage(c->userData, id);
        c->move(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == RouteReached) w->state = WalkerStateDead;
        else RouteEnd(c, w);
        break;
    case WarehousemanActionToGetterSource:
        if ((w = Travel(c, speed)) != NULL) w->actionState = WarehousemanActionTakeFood;
        break;
    case WarehousemanActionTakeFood:
        home = w->buildingId;
        if (++w->waitTicks > 4) {
            amount = c->takeFood(c->userData, home, w->entertainmentBuildingId);
            w = Current(c);
            w->destinationPayload074 = (uint16_t)amount;
            w->resourceId = (uint8_t)*c->pickedFood;
            w->actionState = WarehousemanActionReturnFood;
            w->waitTicks = 0;
            HeadHome(c, w);
        }
        Current(c)->animationFrame = 0;
        break;
    case WarehousemanActionToGranarySource:
        if ((w = Travel(c, speed)) != NULL) w->actionState = WarehousemanActionLoadAtGranary;
        break;
    case WarehousemanActionLoadAtGranary:
        c->cartImage(c->userData, id);
        w = Current(c);
        home = w->buildingId;
        if (++w->waitTicks > 4) {
            amount = c->granaryRemove(c->userData, (int32_t)*c->currentPlayer, w->entertainmentBuildingId,
                w->carrierStockIndex, 400);
            w = Current(c);
            w->destinationPayload074 = (uint16_t)(amount == 400 ? 0 : amount == 0 ? 400 : amount);
            Loaded(c, w, Bld(c, home)->buildingType == Granary ? WarehousemanActionReturnFood : WarehousemanActionReturnGoods);
        }
        Current(c)->animationFrame = 0;
        break;
    case WarehousemanActionToYardForGranary:
        if ((w = Travel(c, speed)) != NULL) w->actionState = WarehousemanActionLoadAtYardForGranary;
        break;
    case WarehousemanActionLoadAtYardForGranary:
        if (++w->waitTicks > 4) Withdraw(c, w, WarehousemanActionReturnFood);
        Current(c)->animationFrame = 0;
        break;
    case WarehousemanActionReturnFood:
        home = w->buildingId;
        if ((w = Travel(c, speed)) != NULL) {
            amount = c->granaryAdd(c->userData, home, w->resourceId, 0, (int16_t)w->destinationPayload074);
            c->unload(c->userData, amount, *c->currentWalker, network, 1);
        }
        break;
    case WarehousemanActionToYardSource:
        w->terrainUsage = TerrainUsagePreferRoads;
        if ((w = Travel(c, speed)) != NULL) w->actionState = WarehousemanActionLoadAtYard;
        break;
    case WarehousemanActionLoadAtYard:
        w->terrainUsage = TerrainUsagePreferRoads;
        if (++w->waitTicks > 4) {
            w->destinationPayload074 = 0;
            Withdraw(c, w, WarehousemanActionReturnGoods);
        }
        Current(c)->animationFrame = 0;
        break;
    case WarehousemanActionReturnGoods:
        w->terrainUsage = TerrainUsagePreferRoads;
        home = w->buildingId;
        if ((w = Travel(c, speed)) != NULL) {
            amount = c->storageDeliver(c->userData, (int32_t)*c->currentPlayer, home, w->resourceId,
                (int16_t)w->destinationPayload074);
            c->unload(c->userData, amount, *c->currentWalker, network, 1);
        }
        break;
    case WalkerActionWaitingForFerry:
        w->animationFrame = 0;
        c->cartImage(c->userData, id);
        w = Current(c);
        w->imageId = c->imageGroups[WalkGroup][0] + *c->imageDirection + 1;
        if (++w->waitTicks > 100) {
            w->waitTicks = 0;
            if (c->queuedForFerry(c->userData, *c->currentWalker) == 0) Current(c)->actionState = WarehousemanActionIdle;
        }
        break;
    case WalkerActionOnFerry:
        w->imageId = 0;
        if (w->cartImageId != 0) w->cartImageId = 0;
        break;
    default:
        w->actionState = WarehousemanActionIdle;
        break;
    }
    Image(c);
}
