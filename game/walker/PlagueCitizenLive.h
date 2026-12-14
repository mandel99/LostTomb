#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

typedef struct PlagueCitizenLive {
    void *userData;
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*setCrossCountry)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*initRoaming)(void *,int32_t); /* 0x004B1DF0 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *shadowImage; /* 0x00F55F54 */
    const int32_t *citizenImage; /* 0x00F56344 */
    const int32_t *deathImage; /* 0x00F56354 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PlagueCitizenLive;
void WalkerPlagueCitizenActionLive(const PlagueCitizenLive *c); /* 0x004AF4E0 */

typedef struct ShowmanRetireLive {
    const int32_t *currentWalker; /* 0x00D056F8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} ShowmanRetireLive;
void WalkerShowmanRetireLive(const ShowmanRetireLive *c); /* 0x004AF4C0 */
