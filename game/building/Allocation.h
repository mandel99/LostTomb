#pragma once
#include "building/HouseHealth.h"
#include "building/OccupancyQuery.h"
#include "map/BuildingTiles.h"
#include "runtime/CityWarning.h"

/* Normalized fields +0/+4 of native20-byte definition rows, not a native overlay. */
typedef struct BuildingAllocationDefinition { uint8_t size,native04; }
    BuildingAllocationDefinition;
extern const BuildingAllocationDefinition buildingAllocationDefinitions[237];
typedef struct BuildingAllocationUndo {
    const int32_t *ready; /* 0x00BC968C */
    const int32_t *mode; /* 0x00BC9694 */
    const int32_t *count; /* 0x00BC95F0 */
    const int16_t *ids; /* 0x00BA746C, 525 entries */
} BuildingAllocationUndo;
typedef struct BuildingAllocationContext {
    MapSurfaceContext *surface;
    const ScenarioPlayerRuntime *players;
    const HouseModel *houseModels; /* 0x0070CDCC */
    /* Normalized C rows of the native 20-byte table at 5D06DC (no overlay). */
    const BuildingAllocationDefinition *definitions;
    const int32_t (*waterPatterns)[24]; /* 0x005CC9E0 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const uint32_t *rotation; /* 0x00BC9714 */
    uint32_t *nextSerial; /* 0x0078D7B4 */
    uint32_t *highestId; /* 0x0078D790 */
    uint32_t *ferryState; /* 0x00BCA310 */
    uint32_t *firstFerry; /* 0x00BC9800 */
    BuildingAllocationUndo undo;
    BuildingRepairQueueEntry *repairQueue; /* 0x009783C0 */
    BuildingRepairDebugOutput outputDebug; /* OutputDebugStringA, IAT 0x0056F0F8 */
    void *debugUserData;
    HouseHealthContext *health;
    CityWarningContext *warnings;
    OccupancyState *occupancy;
} BuildingAllocationContext;

int32_t BuildingAllocate(BuildingAllocationContext *c,
    uint32_t owner,uint32_t kind,int32_t x,int32_t y,
    int32_t contiguous,int32_t selected); /*0046A400*/
void HouseChangeToVacantLots(BuildingAllocationContext *c,
    MapBuildingTilesContext *tiles,int32_t building); /*0046CF40*/
