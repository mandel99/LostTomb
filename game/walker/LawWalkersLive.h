#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

typedef struct ConstableLive {
    void *userData;
    void (*lookForCriminals)(void *,int32_t); /* 0x0048E6F0 */
    void (*playSound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*setCrossCountry)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*initRoaming)(void *,int32_t); /* 0x004B1DF0 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*targetLost)(void *,int32_t); /* 0x004B46B0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F55D8C */
    const int32_t *deathImage; /* 0x00F55D94 */
    const int32_t *attackImage; /* 0x00F55D9C */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} ConstableLive;
void WalkerConstableActionLive(const ConstableLive *c); /* 0x004ABE40 */

/* The magistrate shares the constable states without the criminal search and sounds;
   it fights with its walking frames. The common image cells are unused. */
typedef struct MagistrateLive {
    ConstableLive common;
    const int32_t *walkImage; /* 0x00F5638C */
    const int32_t *deathImage; /* 0x00F56394 */
} MagistrateLive;
void WalkerMagistrateActionLive(const MagistrateLive *c); /* 0x004AC450 */
