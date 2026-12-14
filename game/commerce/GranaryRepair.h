#pragma once

#include <stddef.h>
#include <stdint.h>
#include "commerce/StorageQueries.h"

enum {
    GranaryResourceCount = 36,
    GranaryType = 0x47,
    GranaryCapacity = 3200
};

typedef struct GranaryRepairBuilding {
    uint8_t state;
    int16_t type;
    uint8_t storageId;
    int16_t resourceStored[GranaryResourceCount];
} GranaryRepairBuilding;

typedef struct GranaryRepairStorage {
    uint8_t resourceState[GranaryResourceCount];
    int16_t acceptAmount[GranaryResourceCount];
    int16_t getAmount[GranaryResourceCount];
} GranaryRepairStorage;

void RepairGranaryStock(GranaryRepairBuilding *buildings,
    size_t buildingCount, GranaryRepairStorage *storageRecords);
void RepairGranaryRecords(
    BuildingTypeRecord buildings[BuildingRecordCount],
    BuildingStorageRecord *storages);
/* Buildings 0x007999D8, storages 0x007900B8, the current player's food
 * produced this month at 0x00EA5E54 (0x0045E220). */
int32_t GranaryAddResource(
    BuildingTypeRecord buildings[BuildingRecordCount],
    const BuildingStorageRecord *storages,
    int32_t buildingId, int32_t resource, int32_t produced, int32_t amount,
    int32_t *foodProducedThisMonth);
