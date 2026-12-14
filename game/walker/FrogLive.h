#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"

/* Plague frog walker (Pharaoh.exe 0x004AFEB0): hops at half speed toward the house it
   was assigned to, crosses country onto it and displaces its residents. */
typedef struct FrogLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    void (*setCrossCountry)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*spawnDisplaced)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00459020 */
    void (*outputDebug)(void *,const char *); /* OutputDebugStringA, IAT 0x0056F0F8 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *plagueCountdown; /* 0x0078D7A8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F570FC */
    const int32_t *deathImage; /* 0x00F57114 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} FrogLive;
void WalkerFrogActionLive(const FrogLive *c); /* 0x004AFEB0 */
