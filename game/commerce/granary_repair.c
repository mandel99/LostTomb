#include "pharaoh/commerce/granary_repair.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/building/building_state_ids.h"

static void round_storage_amount(int16_t *amount)
{
    if (*amount < 801) *amount = 800;
    else if (*amount < 1601) *amount = 1600;
    else if (*amount < 2401) *amount = 2400;
    else if (*amount < 3201) *amount = 3200;
}

/* Retained logical-buffer helper; native004D5AD0 uses the record owner below. */
void pharaoh_repair_granary_stock(PharaohGranaryRepairBuilding *buildings,
    size_t building_count, PharaohGranaryRepairStorage *storage_records)
{
    size_t building_id;
    for (building_id = 0; building_id < building_count; ++building_id) {
        PharaohGranaryRepairBuilding *building = &buildings[building_id];
        PharaohGranaryRepairStorage *storage;
        int32_t resource;
        int32_t sum = 0;
        int32_t unused;
        if (building->state != BuildingStateInUse || building->type != PHARAOH_GRANARY_TYPE)
            continue;
        for (resource = 1; resource < PHARAOH_GRANARY_RESOURCE_COUNT;
             ++resource) sum += building->resource_stored[resource];
        unused = PHARAOH_GRANARY_CAPACITY - sum;
        building->resource_stored[0] = (int16_t)(unused < 0 ? 0 : unused);
        storage = &storage_records[building->storage_id];
        for (resource = 1; resource < PHARAOH_GRANARY_RESOURCE_COUNT;
             ++resource) {
            round_storage_amount(&storage->accept_amount[resource]);
            round_storage_amount(&storage->get_amount[resource]);
        }
    }
}

/* Native004D5AD0 with actual264-byte building/196-byte storage records. */
void pharaoh_repair_granary_records(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    PharaohBuildingStorageRecord *storages)
{
    for (int32_t id = 0; id < PHARAOH_BUILDING_RECORD_COUNT; ++id) {
        PharaohBuildingTypeRecord *b = &buildings[id];
        if (b->state != BuildingStateInUse || b->building_type != BuildingGranary) continue;
        int32_t sum = 0;
        for (int32_t resource = 1; resource < 36; ++resource)
            sum += b->granary_resource_stored[resource];
        const int32_t unused = 3200 - sum;
        b->granary_resource_stored[0] = (int16_t)(uint16_t)(unused < 0 ? 0 : unused);
        PharaohBuildingStorageRecord *s = &storages[b->storage_id];
        for (int32_t resource = 1; resource < 36; ++resource) {
            round_storage_amount(&s->accept_amount[resource]);
            round_storage_amount(&s->get_amount[resource]);
        }
    }
}

int32_t pharaoh_granary_add_resource(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohBuildingStorageRecord *storages,
    int32_t building_id, int32_t resource, int32_t produced, int32_t amount,
    int32_t *food_produced_this_month)
{
    if (building_id < 1) return 1;
    PharaohBuildingTypeRecord *const building = &buildings[building_id];
    int16_t *const stored = building->granary_resource_stored;
    if ((building->building_type != BuildingGranary && building->building_type != BuildingGranaryUp) ||
        resource < 1 || resource > 8) return 0;
    int32_t free_capacity = stored[0];
    if (free_capacity <= 0) return 0;
    const PharaohBuildingStorageRecord *const storage =
        &storages[building->storage_id];
    const uint8_t policy = storage->resource_state[resource];
    if (policy == 0 && stored[resource] >= storage->accept_amount[resource])
        return 0;
    if (policy == 2 && stored[resource] >= storage->get_amount[resource])
        return 0;
    if (produced != 0)
        *food_produced_this_month = (int32_t)
            ((uint32_t)*food_produced_this_month + (uint32_t)amount);
    if (amount < free_capacity) {
        stored[resource] = (int16_t)(uint16_t)
            ((uint16_t)stored[resource] + (uint32_t)amount);
        stored[0] = (int16_t)(uint16_t)((uint16_t)stored[0] - (uint32_t)amount);
        return amount;
    }
    stored[resource] = (int16_t)(uint16_t)
        ((uint16_t)stored[resource] + (uint32_t)free_capacity);
    free_capacity = stored[0];
    stored[0] = 0;
    return free_capacity;
}
