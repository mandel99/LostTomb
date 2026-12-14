#include "commerce/WarehouseTrade.h"
#include "commerce/ResourceIds.h"

#include "commerce/StorageQueries.h"
#include "core/PercentageAdjust.h"
#include "simulation/FinanceCalendar.h"
#include "building/BuildingStateIds.h"

enum {
    RoadNone = 0,
    RoadAtFootprint = 1,
    RoadNearby = 2,
    RoadNearbySize = 3,
    RoomCapacity = 400,
    YardRooms = 8,
    LoadAmount = 100,
    ExportBonusPercent = 150,
    CaravanResourceLast = 0x23,

    TutorialPotteryStored = 9,
    TutorialBeerStored = 10,
    TutorialScribe = 12,
    TutorialBricksStored = 13
};

static int IsYard(const BuildingTypeRecord *b)
{
    return b->buildingType == WarehouseYard ||
        b->buildingType == WarehouseYardUpgraded;
}

static void CheckTutorial(const WarehouseTradeContext *context,
    const WarehouseCity *city, int32_t flag, int32_t prerequisite,
    int32_t resource, int32_t minimum)
{
    const TutorialCompletionContext *t = context->tutorial;
    if ((int32_t)*t->missionId == t->rules[flag].missionThreshold &&
        t->flags[flag] == 0 && (prerequisite == 0 || t->flags[prerequisite] != 0) &&
        *t->advisorOverride == 0 && (int32_t)city->storageStored[resource] >= minimum) {
        TutorialSetFlag(t, flag);
    }
}

/* 0x0045AAE0: refresh yard road access and per-resource storage space/stock. */
void WarehouseRebuildStock(WarehouseTradeContext *context, int32_t player)
{
    BuildingTypeRecord *buildings = context->buildings;
    WarehouseCity *city = &context->cities[player];
    const int32_t highest = *context->highestBuildingId;

    for (int32_t resource = ResourceNone; resource < WarehouseResourceCount; ++resource) {
        city->storageSpace[resource] = 0;
        city->storageStored[resource] = 0;
    }
    for (int32_t id = 1; id <= highest; ++id) {
        BuildingTypeRecord *yard = &buildings[id];
        if (yard->state != BuildingStateInUse || !IsYard(yard)) {
            continue;
        }
        yard->hasRoadAccess = RoadNone;
        if (MapHasRoadAccess(context->roadAccess, yard->x, yard->y, yard->size)) {
            yard->hasRoadAccess = RoadAtFootprint;
        } else if (MapHasRoadAccess(context->roadAccess, yard->x, yard->y,
                       RoadNearbySize)) {
            yard->hasRoadAccess = RoadNearby;
        }
    }
    for (int32_t id = 1; id <= highest; ++id) {
        BuildingTypeRecord *room = &buildings[id];
        uint8_t access;
        if (room->state != BuildingStateInUse || room->buildingType != WarehouseRoom) {
            continue;
        }
        access = buildings[BuildingFollowLink(buildings, id)].hasRoadAccess;
        if (access == RoadNone) {
            continue; /* an inaccessible yard leaves the room flag intact */
        }
        room->hasRoadAccess = access;
        if (room->subtype == 0) {
            city->storageSpace[0] += RoomCapacity;
        } else {
            const int32_t stock = room->storageLinkAmount;
            city->storageSpace[room->subtype] += (uint32_t)(RoomCapacity - stock);
            city->storageStored[room->subtype] += (uint32_t)stock;
        }
    }
    CheckTutorial(context, city, TutorialPotteryStored, 0, Pottery, 200);
    CheckTutorial(context, city, TutorialBeerStored, 0, Beer, 300);
    CheckTutorial(context, city, TutorialBricksStored, TutorialScribe, Bricks, 800);
}

/* 0x0045AAA0 */
void WarehouseUpdateStock(WarehouseTradeContext *context)
{
    if (context->cities[1].inUse != 0) {
        WarehouseRebuildStock(context, 1);
    }
}

/* 0x0045D010: a caravan buys one load of the last exportable resource. */
int32_t StorageTradeExport(WarehouseTradeContext *context,
    int32_t player, int32_t buildingId, int32_t trader)
{
    const BuildingTypeRecord *buildings = context->buildings;
    WarehouseCity *city = &context->cities[player];
    int32_t resource = ResourceNone;
    int32_t roomId = buildingId;
    int32_t price;

    if (!IsYard(&buildings[buildingId])) {
        return 0;
    }
    for (int32_t index = 0; index < YardRooms; ++index) {
        const BuildingTypeRecord *room;
        roomId = buildings[roomId].nextPartBuildingId;
        if (roomId <= 0) {
            continue;
        }
        room = &buildings[roomId];
        if (room->storageLinkAmount > 0 &&
            WalkerPhraseTradeCanExport(context->tradeRules, (uint32_t)player,
                trader, room->subtype) != 0) {
            if (StorageyardResourceAmount(buildings, buildingId, room->subtype) <
                    LoadAmount) {
                return 0;
            }
            resource = room->subtype;
        }
    }
    if (resource == ResourceNone) {
        return 0;
    }
    context->withdraw->withdrawn = context->cities[0].storageSpace;
    context->withdraw->stored = context->cities[0].storageStored;
    context->withdraw->cityCursor = &context->cities[0].storageCursor;
    (void)StorageWithdraw(context->withdraw, player, buildingId, resource,
        LoadAmount);
    price = context->prices[resource].sellPrice;
    if (context->cities[*context->currentPlayer].raExportsBonusMonths < 1) {
        city->treasury += price;
        city->exportsThisYear += price;
        return resource;
    }
    /* Native reads the price twice and scales each read separately. */
    city->treasury += AdjustByPercentage(price, ExportBonusPercent);
    city->exportsThisYear += AdjustByPercentage(
        context->prices[resource].sellPrice, ExportBonusPercent);
    return resource;
}

static int32_t NextCaravanResource(int32_t *cursor)
{
    const int32_t value = *cursor;
    *cursor = value + 1;
    if (value + 1 > CaravanResourceLast) {
        *cursor = 1;
    }
    return value;
}

_Static_assert(sizeof(ScenarioPlayerRuntime) ==
    sizeof(WarehouseCity), "one native player record");

static void PayImport(WarehouseTradeContext *context, int32_t player,
    int32_t buildingId, int32_t resource)
{
    /* The warehouse city view is the native 0x49D8-byte player record. */
    FinancePayForImport(
        (ScenarioPlayerRuntime *)(void *)context->cities,
        context->prices, player, buildingId, resource);
}

/* 0x0045D370: a caravan sells one load; the backup cursor tests eligibility
   while the primary cursor still chooses the delivered resource. */
int32_t StorageTradeImport(WarehouseTradeContext *context,
    int32_t player, int32_t buildingId, int32_t trader)
{
    WarehouseCity *city = &context->cities[player];
    const uint32_t current = *context->currentPlayer;

    if (!IsYard(&context->buildings[buildingId])) {
        return 0;
    }
    for (int32_t attempt = 1; attempt <= CaravanResourceLast; ++attempt) {
        if (WalkerPhraseTradeCanImport(context->tradeRules, (uint32_t)player,
                trader, city->caravanImportResource) == 0) {
            (void)NextCaravanResource(&city->caravanImportResource);
            continue;
        }
        {
            const int32_t resource = NextCaravanResource(&city->caravanImportResource);
            if (CityUndoStorageDeliver(context->deliver, current, buildingId,
                    resource, LoadAmount) == LoadAmount) {
                PayImport(context, player, buildingId, resource);
                return resource;
            }
        }
        for (int32_t backup = 1; backup <= CaravanResourceLast; ++backup) {
            (void)NextCaravanResource(&city->caravanBackupImportResource);
            if (WalkerPhraseTradeCanImport(context->tradeRules, (uint32_t)player,
                    trader, city->caravanBackupImportResource) != 0) {
                const int32_t resource = NextCaravanResource(&city->caravanImportResource);
                if (CityUndoStorageDeliver(context->deliver, current, buildingId,
                        resource, LoadAmount) == LoadAmount) {
                    PayImport(context, player, buildingId, resource);
                    return resource;
                }
            }
        }
        return 0;
    }
    return 0;
}
