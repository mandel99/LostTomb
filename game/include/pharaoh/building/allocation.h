#ifndef PHARAOH_BUILDING_ALLOCATION_H
#define PHARAOH_BUILDING_ALLOCATION_H
#include "pharaoh/building/house_health.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/map/building_tiles.h"
#include "pharaoh/runtime/city_warning.h"

/* Normalized fields +0/+4 of native20-byte definition rows, not a native overlay. */
typedef struct PharaohBuildingAllocationDefinition { uint8_t size,native_04; }
    PharaohBuildingAllocationDefinition;
extern const PharaohBuildingAllocationDefinition pharaoh_building_allocation_definitions[237];
typedef struct PharaohBuildingAllocationUndo {
    const int32_t *ready; /* 0x00BC968C */
    const int32_t *mode; /* 0x00BC9694 */
    const int32_t *count; /* 0x00BC95F0 */
    const int16_t *ids; /* 0x00BA746C, 525 entries */
} PharaohBuildingAllocationUndo;
typedef struct PharaohBuildingAllocationContext {
    PharaohMapSurfaceContext *surface;
    const PharaohScenarioPlayerRuntime *players;
    const PharaohHouseModel *house_models; /* 0x0070CDCC */
    /* Normalized C rows of the native 20-byte table at 5D06DC (no overlay). */
    const PharaohBuildingAllocationDefinition *definitions;
    const int32_t (*water_patterns)[24]; /* 0x005CC9E0 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    const uint32_t *rotation; /* 0x00BC9714 */
    uint32_t *next_serial; /* 0x0078D7B4 */
    uint32_t *highest_id; /* 0x0078D790 */
    uint32_t *ferry_state; /* 0x00BCA310 */
    uint32_t *first_ferry; /* 0x00BC9800 */
    PharaohBuildingAllocationUndo undo;
    PharaohBuildingRepairQueueEntry *repair_queue; /* 0x009783C0 */
    PharaohBuildingRepairDebugOutput output_debug; /* OutputDebugStringA, IAT 0x0056F0F8 */
    void *debug_user_data;
    PharaohHouseHealthContext *health;
    PharaohCityWarningContext *warnings;
    PharaohOccupancyState *occupancy;
} PharaohBuildingAllocationContext;

int32_t pharaoh_building_allocate(PharaohBuildingAllocationContext *c,
    uint32_t owner,uint32_t kind,int32_t x,int32_t y,
    int32_t contiguous,int32_t selected); /*0046A400*/
void pharaoh_house_change_to_vacant_lots(PharaohBuildingAllocationContext *c,
    PharaohMapBuildingTilesContext *tiles,int32_t building); /*0046CF40*/
#endif
