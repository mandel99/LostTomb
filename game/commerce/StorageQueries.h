#pragma once

#include <stdint.h>
#include "building/TypeQueries.h"

enum {
    StorageResourceSlots = 98,
    StorageAcceptModeStride = 196,
    BuildingStorageCount = 200
};

typedef struct BuildingStorageRecord {
    int32_t reserved00;
    int16_t buildingId;
    int16_t reserved06;
    uint8_t inUse;
    uint8_t emptyAll;
    uint8_t resourceState[36];
    uint8_t reserved2e[6];
    int16_t acceptAmount[36];
    int16_t getAmount[36];
} BuildingStorageRecord;

_Static_assert(sizeof(BuildingStorageRecord) == 0xc4,
    "native building-storage record layout");

typedef struct BazaarStockRecord {
    uint8_t reserved000[0x56];
    int16_t resourceAmounts[30];
    uint8_t reserved092[BuildingRecordSize - 0x92];
} BazaarStockRecord;

typedef struct GranaryDispatchBuilding {
    uint8_t reserved000[0x10];
    int16_t buildingType;
    uint8_t reserved012[0x40 - 0x12];
    int16_t numWorkers;
    uint8_t reserved042[0x14];
    int16_t resourceStored[9];
    uint8_t reserved068[0x59];
    uint8_t storageId;
    uint8_t reserved0c2[0x46];
} GranaryDispatchBuilding;

_Static_assert(sizeof(GranaryDispatchBuilding) ==
    BuildingRecordSize, "native granary dispatch building layout");

_Static_assert(sizeof(BazaarStockRecord) == BuildingRecordSize,
    "bazaar stock view must match the native building stride");

typedef struct StorageLimitState {
    int16_t buildingType;
    uint8_t owner;
    int32_t *ordersScroll;
    int32_t displayMode;
    int32_t storageResourceCount;
    const int32_t *storageResources;
    const int32_t *foodResources;
    int32_t row;
    uint32_t action;
    uint8_t *acceptModes;
    int16_t *policyZeroLimits;
    int16_t *policyOtherLimits;
    uint8_t *redrawRequested;
} StorageLimitState;

int32_t StorageCountWanted(int32_t first, int32_t second);
uint32_t BuyerFoodLoadsGranary(
    const BazaarStockRecord buildings[BuildingRecordCount],
    int32_t actor, int32_t resource, int32_t bazaarId, int32_t sourceId,
    int32_t committed, int32_t category);
/* Native 0x004963B0 takes a dead word after the resource; the bazaar
   records are the building records at 0x007999D8. */
uint32_t BuyerGoodsLoadsStorageyard(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const BazaarStockRecord bazaars[BuildingRecordCount],
    int32_t resource, int32_t bazaarId, int32_t sourceId,
    int32_t committed, int32_t category);
/* Native 0x00496460 takes a dead word before the resource. */
uint32_t BuyerFoodLoadsStorageyard(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const BazaarStockRecord bazaars[BuildingRecordCount],
    int32_t resource, int32_t bazaarId, int32_t sourceId,
    int32_t committed, int32_t category);
int32_t StorageImageLevel(int32_t amount);
int32_t StorageOrdersVisibleRows(int32_t displayMode);
/* Native 0x0040C6B0 reads the direction 0x00D3B198, display mode 0x00E38E68,
   resource count 0x00F53E6C and the scroll at +0xE0 of the selected
   building 0x00EADD6C, and sets the redraw byte 0x00E38DCA. */
void StorageOrdersScroll(uint32_t direction, int32_t displayMode,
    int32_t resourceCount, int32_t *scroll, uint8_t *redrawRequested);
void StorageOrdersAdjustLimit(StorageLimitState *state);
void StorageChooseWanted(int32_t firstPercent,
    int32_t secondPercent, int32_t count, uint8_t *firstSlot,
    uint8_t *secondSlot, uint32_t *action);
int32_t StorageyardResourceAmount(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, int32_t resource);
int32_t StorageyardGetSpaceInfo(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId);
int32_t GranaryResourceToSend(
    const GranaryDispatchBuilding buildings[BuildingRecordCount],
    const BuildingModelRecord models[BuildingModelRecordCount],
    const BuildingStorageRecord storage[BuildingStorageCount],
    int32_t buildingId, int32_t wanted);
void BuildingStorageClearAll(
    BuildingStorageRecord storage[BuildingStorageCount]);
