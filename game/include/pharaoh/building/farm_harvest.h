#ifndef PHARAOH_BUILDING_FARM_HARVEST_H
#define PHARAOH_BUILDING_FARM_HARVEST_H

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohFarmHarvestBuilding {
    uint8_t state;
    int16_t type;
    int16_t num_workers;
    int16_t labor_days_first;
    int16_t laborer_id;
    int32_t granary_resource_none;
} PharaohFarmHarvestBuilding;

typedef struct PharaohFarmHarvestWalker {
    uint8_t state;
    uint8_t type;
    uint8_t action_state;
} PharaohFarmHarvestWalker;

typedef struct PharaohFarmHarvestOperations {
    int32_t (*is_farm)(void *user_data, int32_t building_id);
    int32_t (*is_on_floodplain)(void *user_data, int32_t building_id);
    int32_t (*harvest_enabled)(void *user_data, int32_t crop);
    int32_t (*growth_percentage)(void *user_data, int32_t building_id);
    void (*start_new_production)(void *user_data, int32_t building_id);
    void (*place_farm)(void *user_data, int32_t building_id, int32_t value);
    int32_t (*has_water_access)(void *user_data, int32_t building_id);
    void (*reduce_fertility)(void *user_data, int32_t building_id,
        int32_t percentage);
    void (*laborer_find_work)(void *user_data, int32_t walker_id);
    int32_t (*is_floodplain_farm)(void *user_data, int32_t building_id);
    int32_t (*expected_produce)(void *user_data, int32_t building_id,
        int32_t include_progress);
    void (*show_warning)(void *user_data, int32_t warning_id);
} PharaohFarmHarvestOperations;

typedef struct PharaohFarmHarvestContext {
    PharaohFarmHarvestBuilding *buildings;
    size_t building_count;
    PharaohFarmHarvestWalker *walkers;
    size_t walker_count;
    int32_t day;
    int32_t flood_state;
    int32_t osiris_double_farm_yield;
    int32_t *osiris_double_yield_used;
    PharaohFarmHarvestOperations operations;
    void *user_data;
} PharaohFarmHarvestContext;

int32_t pharaoh_farm_harvest_loads(
    PharaohFarmHarvestContext *context, int32_t building_id);
void pharaoh_farm_warn_food_storage(PharaohFarmHarvestContext *context);

#endif
