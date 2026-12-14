#pragma once
#include "map/FerryRouting.h"
#include "scenario/PlayerRecord.h"
typedef struct FishingContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    int32_t *resultX; /* 0x00D3B4E4 */
    int32_t *resultY; /* 0x00D3B4E0 */
    FerryMapContext *map;
    int16_t *slotWalkers;
    void *userData;
    int32_t (*selectDestination)(void *, int32_t, int32_t, uint8_t, int32_t, uint8_t); /* 0x00445AC0 */
} FishingContext;
int32_t FishingSelectDestination(const FishingContext *c, int32_t buildingId); /* 0x00495950 */
void FishingWaitAtBuilding(const FishingContext *c, int32_t walkerId, int32_t buildingId); /* 0x004A4770 */
