#pragma once
#include "building/TypeQueries.h"
#include "ui/WalkerPhraseLive.h"
#include "scenario/PlayerRecord.h"

typedef struct FishingTradeLive {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const WalkerPhraseResource *resources; /* 0x0077AF00, stride 0x58 */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    void *user;
    int32_t (*selectDestination)(void *, int32_t x, int32_t y,
        uint8_t boatKind, int32_t distance, uint8_t network); /* 0x00445670 */
} FishingTradeLive;
int32_t FishingTradeSelectDestination(const FishingTradeLive *, int32_t buildingId); /* 0x00495840 */
