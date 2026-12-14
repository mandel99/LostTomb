#include "commerce/GranaryRepair.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"

static void RoundStorageAmount(int16_t *amount)
{
    if (*amount < 801) *amount = 800;
    else if (*amount < 1601) *amount = 1600;
    else if (*amount < 2401) *amount = 2400;
    else if (*amount < 3201) *amount = 3200;
}

/* Retained logical-buffer helper; native004D5AD0 uses the record owner below. */
void RepairGranaryStock(GranaryRepairBuilding *buildings,
    size_t buildingCount, GranaryRepairStorage *storageRecords)
{
    size_t buildingId;
    for (buildingId = 0; buildingId < buildingCount; ++buildingId) {
        GranaryRepairBuilding *building = &buildings[buildingId];
        GranaryRepairStorage *storage;
        int32_t resource;
        int32_t sum = 0;
        int32_t unused;
        if (building->state != BuildingStateInUse || building->type != GranaryType)
            continue;
        for (resource = Grain; resource < GranaryResourceCount;
             ++resource) sum += building->resourceStored[resource];
        unused = GranaryCapacity - sum;
        building->resourceStored[0] = (int16_t)(unused < 0 ? 0 : unused);
        storage = &storageRecords[building->storageId];
        for (resource = Grain; resource < GranaryResourceCount;
             ++resource) {
            RoundStorageAmount(&storage->acceptAmount[resource]);
            RoundStorageAmount(&storage->getAmount[resource]);
        }
    }
}

/* Native004D5AD0 with actual264-byte building/196-byte storage records. */
void RepairGranaryRecords(
    BuildingRecord buildings[BuildingRecordCount],
    BuildingStorageRecord *storages)
{
    for (int32_t id = 0; id < BuildingRecordCount; ++id) {
        BuildingRecord *b = &buildings[id];
        if (b->state != BuildingStateInUse || b->buildingType != Granary) continue;
        int32_t sum = 0;
        for (int32_t resource = Grain; resource < ResourceStorableEnd; ++resource)
            sum += b->granaryResourceStored[resource];
        const int32_t unused = 3200 - sum;
        b->granaryResourceStored[0] = (int16_t)(uint16_t)(unused < 0 ? 0 : unused);
        BuildingStorageRecord *s = &storages[b->storageId];
        for (int32_t resource = Grain; resource < ResourceStorableEnd; ++resource) {
            RoundStorageAmount(&s->acceptAmount[resource]);
            RoundStorageAmount(&s->getAmount[resource]);
        }
    }
}

int32_t GranaryAddResource(
    BuildingRecord buildings[BuildingRecordCount],
    const BuildingStorageRecord *storages,
    int32_t buildingId, int32_t resource, int32_t produced, int32_t amount,
    int32_t *foodProducedThisMonth)
{
    if (buildingId < 1) return 1;
    BuildingRecord *const building = &buildings[buildingId];
    int16_t *const stored = building->granaryResourceStored;
    if ((building->buildingType != Granary && building->buildingType != GranaryUp) ||
        resource < Grain || resource > GameMeat) return 0;
    int32_t freeCapacity = stored[0];
    if (freeCapacity <= 0) return 0;
    const BuildingStorageRecord *const storage =
        &storages[building->storageId];
    const uint8_t policy = storage->resourceState[resource];
    if (policy == 0 && stored[resource] >= storage->acceptAmount[resource])
        return 0;
    if (policy == 2 && stored[resource] >= storage->getAmount[resource])
        return 0;
    if (produced != 0)
        *foodProducedThisMonth = (int32_t)
            ((uint32_t)*foodProducedThisMonth + (uint32_t)amount);
    if (amount < freeCapacity) {
        stored[resource] = (int16_t)(uint16_t)
            ((uint16_t)stored[resource] + (uint32_t)amount);
        stored[0] = (int16_t)(uint16_t)((uint16_t)stored[0] - (uint32_t)amount);
        return amount;
    }
    stored[resource] = (int16_t)(uint16_t)
        ((uint16_t)stored[resource] + (uint32_t)freeCapacity);
    freeCapacity = stored[0];
    stored[0] = 0;
    return freeCapacity;
}
