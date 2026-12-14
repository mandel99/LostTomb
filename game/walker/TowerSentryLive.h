#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct TowerSentryLive {
    void *userData;
    void (*setDead)(void *, int32_t walker); /* 0x004BD250 */
    void (*melee)(void *, int32_t walker); /* 0x004B17D0 */
    void (*wait)(void *, int32_t walker); /* 0x004B1D50 */
    void (*move)(void *, int32_t walker, int32_t speed); /* 0x004A5DA0 */
    void (*detach)(void *, int32_t walker); /* 0x004B3250 */
    int32_t (*findFreeTile)(void *, int32_t x, int32_t y, int32_t size); /* 0x004807D0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *sentryImage; /* 0x00F563BC */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *freeTileX; /* 0x00D3B4E4, written by findFreeTile */
    const int32_t *freeTileY; /* 0x00D3B4E0 */
    const int16_t *alertPoint; /* 0x00BCBA02: x, y and target of formation 0 */
    CityRecord *players; /* 0x00EA1870 */
    const WalkerTypeProperties *properties; /* 0x007090CC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} TowerSentryLive;
void WalkerTowerSentryActionLive(const TowerSentryLive *c); /* 0x00497010 */
