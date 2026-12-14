/* Storage resources to fetch first. */
#include "commerce/StorageGatheringRank.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>
#include "scenario/PlayerRecord.h"
#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "commerce/TradeIds.h"


void StorageGatheringRank(const StorageGatheringContext *c,
    const StorageGatheringOperations *o, int32_t building, int32_t *firstResource,
    int32_t *secondResource, int32_t *firstPercent, int32_t *secondPercent,
    int32_t *firstSource, int32_t *secondSource)
{
    const BuildingTypeRecord *b = (const BuildingTypeRecord *)(const void *)c->buildings + building;
    /* storagePolicies is the first storage's resourceState. */
    const BuildingStorageRecord *storage = (const BuildingStorageRecord *)(const void *)
        (c->storagePolicies - offsetof(BuildingStorageRecord, resourceState)) + b->storageId;
    const int32_t savedX = *c->roadX, savedY = *c->roadY;
    const int16_t type = b->buildingType;
    const int granary = type == Granary || type == GranaryUp;
    const int32_t count = granary ? *c->granaryCount : *c->yardCount;
    const int32_t *list = granary ? c->granaryResources : c->yardResources;
    int32_t values[36], percent = 100;
    int gather = 0;

    if (count <= 0) {
        return;
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t r = list[i];
        int16_t capacity;
        values[r] = 100;
        if (storage->resourceState[r] != StorageOrderGet) {
            continue;
        }
        gather = 1;
        capacity = storage->getAmount[r];
        if (type == StorageYard) {
            if (o->storageAmount(o->userData, building, r) >= capacity) {
                percent = 100;
            } else if (r > 0) {
                percent = (int32_t)((uint32_t)o->storageAmount(o->userData, building, r) * 100u)
                    / capacity;
            }
        } else {
            const int16_t amount = b->resourceStock[r];
            if (amount >= capacity) {
                percent = 100;
            } else if (r > 0) {
                percent = (int32_t)((uint32_t)(int32_t)amount * 100u) / capacity;
            }
        }
        values[r] = percent;
    }
    if (!gather) {
        return;
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t r = list[i];
        const int32_t source = o->gatheringSource(o->userData, building, r, 0);
        int32_t stop;
        stop = ((const ScenarioPlayerRuntime *)(const void *)c->players +
            *c->currentPlayer)->resourceStockpiled[r];
        if (stop != 0 || source == 0) {
            continue;
        }
        percent = values[r];
        if (percent < *firstPercent) {
            *secondPercent = *firstPercent;
            *secondResource = *firstResource;
            *secondSource = *firstSource;
            *firstPercent = percent;
            *firstResource = r;
            *firstSource = source;
        } else if (percent < *secondPercent) {
            *secondPercent = percent;
            *secondResource = r;
            *secondSource = source;
        }
    }
    *c->roadX = savedX;
    *c->roadY = savedY;
}
