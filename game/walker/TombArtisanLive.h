#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"

/* Tomb artisan walker (Pharaoh.exe 0x004B0760): roams from its guild until a paint or
   lamp task is found, walks onto the royal tomb and works it through the tomb objects. */
typedef struct TombArtisanLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*findPaintTask)(void *,int32_t,int32_t,int32_t); /* 0x004BC2E0 */
    int32_t (*findLampTask)(void *,int32_t,int32_t,int32_t); /* 0x004BC3B0 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*workTick)(void *,void *,int32_t,int32_t,int32_t); /* 0x00547E20, receiver first */
    void *smallTomb; /* 0x006F9320 */
    void *mediumTomb; /* 0x006F5648 */
    void *largeTomb; /* 0x006DE9E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F57164 */
    const int32_t *deathImage; /* 0x00F5716C */
    const int32_t *workImage; /* 0x00F5717C */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} TombArtisanLive;
void WalkerTombArtisanActionLive(const TombArtisanLive *c); /* 0x004B0760 */
