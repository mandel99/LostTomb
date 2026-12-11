#ifndef PHARAOH_BUILDING_FARM_HARVEST_H
#define PHARAOH_BUILDING_FARM_HARVEST_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"

/* The farm object 0x00BCA350 is the thiscall receiver of every farm query. */
typedef struct PharaohFarmHarvestOperations {
    uint8_t (*is_farm)(void *user_data, int32_t building_id); /* 0x00488030 */
    uint8_t (*is_on_floodplain)(void *user_data, int32_t building_id); /* 0x004894A0 */
    int32_t (*growth_percentage)(void *user_data, int32_t building_id); /* 0x004883D0 */
    void (*start_new_production)(void *user_data, int32_t building_id); /* 0x00455C30 */
    void (*place_farm)(void *user_data, int32_t building_id, int32_t value); /* 0x00488E60 */
    uint8_t (*has_water_access)(void *user_data, int32_t building_id); /* 0x004890F0 */
    void (*reduce_fertility)(void *user_data, int32_t building_id,
        int32_t percentage); /* 0x00489180 */
    void (*laborer_find_work)(void *user_data, int32_t walker_id); /* 0x004BEEB0, ecx 0x00D05720 */
} PharaohFarmHarvestOperations;

typedef struct PharaohFarmHarvestContext {
    /* Farm object bytes +0..+9: harvest enabled per crop. A building that is
     * no farm has crop -1 and reads the byte before the object. */
    const uint8_t *crop_harvest_enabled; /* 0x00BCA350 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int32_t day; /* 0x0078D7C4 */
    int32_t flood_state; /* 0x00D386D4 */
    int32_t osiris_double_farm_yield; /* 0x00EA6204, current player record */
    uint8_t *osiris_double_yield_used; /* 0x00BCA348 */
    PharaohFarmHarvestOperations operations;
    void *user_data;
} PharaohFarmHarvestContext;

typedef struct PharaohFarmStorageOperations {
    int32_t (*is_floodplain_farm)(void *user_data, int32_t building_id); /* 0x00488050 */
    uint8_t (*is_farm)(void *user_data, int32_t building_id); /* 0x00488030 */
    int32_t (*expected_produce)(void *user_data, int32_t building_id,
        int32_t include_progress); /* 0x00488140 */
    int32_t (*growth_percentage)(void *user_data, int32_t building_id); /* 0x004883D0 */
    void (*show_warning)(void *user_data, int32_t warning_id); /* 0x004E2970 */
} PharaohFarmStorageOperations;

typedef struct PharaohFarmStorageContext {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t osiris_double_farm_yield; /* 0x00EA6204, current player record */
    PharaohFarmStorageOperations operations;
    void *user_data;
} PharaohFarmStorageContext;

int32_t pharaoh_farm_harvest_loads(
    PharaohFarmHarvestContext *context, int32_t building_id);
void pharaoh_farm_warn_food_storage(PharaohFarmStorageContext *context);

/* The farm object constructor 0x00487F70 keeps no state and returns the
   receiver; the static initializer 0x00487F60 runs it on 0x00BCA350. */
void *pharaoh_farm_object_construct(void *farm); /* 0x00487F70 */
void *pharaoh_farm_object_static_init(void *farm); /* 0x00487F60 */
#endif
