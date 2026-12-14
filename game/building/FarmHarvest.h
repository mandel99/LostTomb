#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

/* The farm object 0x00BCA350 is the thiscall receiver of every farm query. */
typedef struct FarmHarvestOperations {
    uint8_t (*isFarm)(void *userData, int32_t buildingId); /* 0x00488030 */
    uint8_t (*isOnFloodplain)(void *userData, int32_t buildingId); /* 0x004894A0 */
    int32_t (*growthPercentage)(void *userData, int32_t buildingId); /* 0x004883D0 */
    void (*startNewProduction)(void *userData, int32_t buildingId); /* 0x00455C30 */
    void (*placeFarm)(void *userData, int32_t buildingId, int32_t value); /* 0x00488E60 */
    uint8_t (*hasWaterAccess)(void *userData, int32_t buildingId); /* 0x004890F0 */
    void (*reduceFertility)(void *userData, int32_t buildingId,
        int32_t percentage); /* 0x00489180 */
    void (*laborerFindWork)(void *userData, int32_t walkerId); /* 0x004BEEB0, ecx 0x00D05720 */
} FarmHarvestOperations;

typedef struct FarmHarvestContext {
    /* Farm object bytes +0..+9: harvest enabled per crop. A building that is
     * no farm has crop -1 and reads the byte before the object. */
    const uint8_t *cropHarvestEnabled; /* 0x00BCA350 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int32_t day; /* 0x0078D7C4 */
    int32_t floodState; /* 0x00D386D4 */
    int32_t osirisDoubleFarmYield; /* 0x00EA6204, current player record */
    uint8_t *osirisDoubleYieldUsed; /* 0x00BCA348 */
    FarmHarvestOperations operations;
    void *userData;
} FarmHarvestContext;

typedef struct FarmStorageOperations {
    int32_t (*isFloodplainFarm)(void *userData, int32_t buildingId); /* 0x00488050 */
    uint8_t (*isFarm)(void *userData, int32_t buildingId); /* 0x00488030 */
    int32_t (*expectedProduce)(void *userData, int32_t buildingId,
        int32_t includeProgress); /* 0x00488140 */
    int32_t (*growthPercentage)(void *userData, int32_t buildingId); /* 0x004883D0 */
    void (*showWarning)(void *userData, int32_t warningId); /* 0x004E2970 */
} FarmStorageOperations;

typedef struct FarmStorageContext {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t osirisDoubleFarmYield; /* 0x00EA6204, current player record */
    FarmStorageOperations operations;
    void *userData;
} FarmStorageContext;

int32_t FarmHarvestLoads(
    FarmHarvestContext *context, int32_t buildingId);
void FarmWarnFoodStorage(FarmStorageContext *context);

/* The farm object constructor 0x00487F70 keeps no state and returns the
   receiver; the static initializer 0x00487F60 runs it on 0x00BCA350. */
void *FarmObjectConstruct(void *farm); /* 0x00487F70 */
void *FarmObjectStaticInit(void *farm); /* 0x00487F60 */
