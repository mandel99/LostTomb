#include "commerce/StorageQueries.h"
#include "runtime/DisplayModeIds.h"
#include "building/BuildingTypeIds.h"
#include "core/MemoryFill.h"
#include "core/PercentageScale.h"
#include "commerce/ResourceIds.h"
#include "commerce/TradeIds.h"
#include "walker/WalkerMotionIds.h"

/* Complete one-callee C translation of Pharaoh.exe 0x0045CE90. */
int32_t GranaryResourceToSend(
    const GranaryDispatchBuilding buildings[BuildingRecordCount],
    const BuildingModelRecord models[BuildingModelRecordCount],
    const BuildingStorageRecord storage[BuildingStorageCount],
    int32_t buildingId, int32_t wanted)
{
    const GranaryDispatchBuilding *building = &buildings[buildingId];
    const uint8_t *modes = storage[building->storageId].resourceState;
    int32_t resource;
    if (ScaleValueToPercent(building->numWorkers,
        models[building->buildingType].laborers).value < 50) {
        return -1;
    }
    if (wanted != 0) {
        for (resource = Grain; resource <= GameMeat; ++resource) {
            if (modes[resource] == StorageOrderGet) return 0;
        }
    }
    for (resource = Grain; resource <= GameMeat; ++resource) {
        if (modes[resource] == 3u &&
            building->resourceStored[resource] != 0) {
            return resource;
        }
    }
    return -1;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0046B0E0. */
void BuildingStorageClearAll(
    BuildingStorageRecord storage[BuildingStorageCount])
{
    MemoryFillBytes((uint32_t *)(void *)storage,
        (uint32_t)(sizeof(*storage) * BuildingStorageCount), 0);
}

/* Complete C translation of Pharaoh.exe 0x004611D0. */
void StorageChooseWanted(int32_t firstPercent,
    int32_t secondPercent, int32_t count, uint8_t *firstSlot,
    uint8_t *secondSlot, uint32_t *action)
{
    if (count == 0) {
        *firstSlot = 0;
        *secondSlot = 0;
        *action = 0;
    } else if (count == 1) {
        *secondSlot = 1;
        if (firstPercent < 50) {
            *firstSlot = 1;
            *action = 2;
        } else if (firstPercent < 100) {
            *firstSlot = 0;
            *action = 1;
        } else {
            *firstSlot = 0;
            *action = 0;
        }
    } else {
        if (firstPercent > 100 && secondPercent > 100) {
            *action = 0;
            *secondSlot = 0;
            *firstSlot = 0;
        }
        if (firstPercent < 50 && secondPercent > 100) {
            *action = 2;
            *secondSlot = 1;
            *firstSlot = 1;
        }
        if (firstPercent < 100) {
            if (secondPercent > 100) {
                *action = 1;
                *secondSlot = 1;
                *firstSlot = 0;
            }
            if (secondPercent < 100) {
                *action = 2;
                *secondSlot = 0;
                *firstSlot = 1;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x0045D570. */
int32_t StorageyardGetSpaceInfo(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId)
{
    int32_t step;
    int32_t unfinished = 0;
    int32_t total = 0;

    for (step = 0; step < 8; ++step) {
        buildingId = buildings[buildingId].nextStorageBuildingId;
        if (buildingId < 1) return 0;
        if (buildings[buildingId].subtype == 0) ++unfinished;
        else total += buildings[buildingId].storageLinkAmount;
    }
    if (unfinished > 0) return 0;
    return total < 3200 ? 2 : 1;
}

/* Complete C translation of Pharaoh.exe 0x0045D510. The root record links
 * to at most eight storage-bay building records through native offset 0x3a. */
int32_t StorageyardResourceAmount(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, int32_t resource)
{
    int32_t slot;
    int32_t total = 0;
    for (slot = 0; slot < 8; ++slot) {
        buildingId = buildings[buildingId].nextStorageBuildingId;
        if (buildingId < 1) return 0;
        if (buildings[buildingId].subtype != 0 &&
            buildings[buildingId].subtype == resource) {
            total += buildings[buildingId].loadsStoredRender;
        }
    }
    return total;
}

/* Complete C translation of Pharaoh.exe 0x0045BB30. */
int32_t StorageCountWanted(int32_t first, int32_t second)
{
    return (first != 0) + (second != 0);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00496550. */
uint32_t BuyerFoodLoadsGranary(
    const BazaarStockRecord buildings[BuildingRecordCount],
    int32_t actor, int32_t resource, int32_t bazaarId, int32_t sourceId,
    int32_t committed, int32_t category)
{
    const int32_t limit = category == 0 ? 800 : 600;
    const int32_t need = limit - buildings[bazaarId].resourceAmounts[category]
        - committed;
    int32_t stock;
    uint32_t capacity;
    uint32_t loads;
    (void)actor;
    if (need < 1) return 0;
    capacity = (uint32_t)(need / 100 + 1);
    stock = buildings[sourceId].resourceAmounts[resource];
    if (stock >= 800) loads = 8;
    else if (stock >= 100) loads = (uint32_t)(stock / 100);
    else loads = stock > 0 ? 1u : 0u;
    if ((int32_t)capacity < (int32_t)loads) loads = capacity;
    return (int32_t)loads > 0 ? loads : 0;
}

static uint32_t StorageyardLoadCount(int32_t need, int32_t stock,
    int32_t maximumLoads)
{
    int32_t capacity;
    int32_t loads;
    if (need < 1) return 0;
    capacity = need / 100 + 1;
    if (stock >= maximumLoads * 100) loads = maximumLoads;
    else if (stock >= 100) loads = stock / 100;
    else loads = stock > 0 ? 1 : 0;
    if (capacity < loads) loads = capacity;
    return loads > 0 ? (uint32_t)loads : 0u;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004963B0. */
uint32_t BuyerGoodsLoadsStorageyard(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const BazaarStockRecord bazaars[BuildingRecordCount],
    int32_t resource, int32_t bazaarId, int32_t sourceId,
    int32_t committed, int32_t category)
{
    const int32_t need = 400 - bazaars[bazaarId].resourceAmounts[category]
        - committed;
    const int32_t stock = StorageyardResourceAmount(
        buildings, sourceId, resource);
    return StorageyardLoadCount(need, stock, 4);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00496460. */
uint32_t BuyerFoodLoadsStorageyard(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const BazaarStockRecord bazaars[BuildingRecordCount],
    int32_t resource, int32_t bazaarId, int32_t sourceId,
    int32_t committed, int32_t category)
{
    const int32_t stock = StorageyardResourceAmount(
        buildings, sourceId, resource);
    const int32_t limit = category == 0 ? 800 : 600;
    const int32_t need = limit - bazaars[bazaarId].resourceAmounts[category]
        - committed;
    return StorageyardLoadCount(need, stock, 8);
}

/* Complete C translation of Pharaoh.exe 0x0045B490. */
int32_t StorageImageLevel(int32_t amount)
{
    if (amount == 400) return 3;
    if (amount >= 300 && amount < 400) return 2;
    if (amount >= 200 && amount < 300) return 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00502780. */
int32_t StorageOrdersVisibleRows(int32_t displayMode)
{
    if (displayMode == DisplayMode640x480) return 15;
    if (displayMode == DisplayMode800x600) return 21;
    if (displayMode == DisplayMode1024x768) return 24;
    return 10;
}

/* Complete C translation of Pharaoh.exe 0x0040C6B0. */
void StorageOrdersScroll(uint32_t direction, int32_t displayMode,
    int32_t resourceCount, int32_t *scroll, uint8_t *redrawRequested)
{
    int32_t visibleRows;

    if (direction == WalkerDirectionTop) {
        --*scroll;
        if (*scroll < 1) {
            *scroll = 1;
            *redrawRequested = 1;
            return;
        }
    } else {
        ++*scroll;
        visibleRows = StorageOrdersVisibleRows(displayMode);
        if (resourceCount < visibleRows - 1 + *scroll) {
            visibleRows = StorageOrdersVisibleRows(displayMode);
            *scroll = resourceCount - visibleRows + 1;
        }
    }
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00406460. */
void StorageOrdersAdjustLimit(StorageLimitState *state)
{
    int32_t visibleRows;
    int32_t resource;
    int32_t limitIndex;
    int32_t limit;
    uint8_t policy;
    int16_t *limits;
    bool redrawFirst;

    if (*state->ordersScroll == 0) {
        *state->ordersScroll = 1;
    } else {
        visibleRows = StorageOrdersVisibleRows(
            state->displayMode);
        if (visibleRows < *state->ordersScroll) {
            visibleRows = StorageOrdersVisibleRows(
                state->displayMode);
            *state->ordersScroll =
                state->storageResourceCount - visibleRows + 1;
        }
    }

    if (state->buildingType == StorageYard || state->buildingType == StorageYardUp) {
        resource = state->storageResources[
            *state->ordersScroll + state->row - 1];
    } else {
        resource = state->foodResources[state->row];
    }

    if (state->action != 0u && state->action != 1u) {
        *state->redrawRequested = 1;
        return;
    }

    policy = state->acceptModes[
        state->owner * StorageAcceptModeStride + resource];
    limitIndex = state->owner * StorageResourceSlots + resource;
    limits = policy == 0u ? state->policyZeroLimits :
        state->policyOtherLimits;
    limit = limits[limitIndex];
    redrawFirst = policy == 0u;

    if (state->action == 1u) {
        limit -= 800;
        if (limit < 800) {
            limit = 800;
            redrawFirst = true;
        }
    } else {
        limit += 800;
        if (limit > 3200) limit = 3200;
    }

    if (redrawFirst) {
        *state->redrawRequested = 1;
        limits[limitIndex] = (int16_t)limit;
    } else {
        limits[limitIndex] = (int16_t)limit;
        *state->redrawRequested = 1;
    }
}
