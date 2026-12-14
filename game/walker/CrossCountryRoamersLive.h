#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Roamers that leave their building across country to a road tile, roam the
   streets and cross country back: tax collector (Pharaoh.exe 0x0048C2B0) and
   architect (0x0048C6A0). */
typedef struct CrossCountryRoamerLive {
    void *userData;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*crossCountrySetup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*crossCountryAdvance)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*patrolTarget)(void *,int32_t); /* 0x004B1DF0 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} CrossCountryRoamerLive;
void WalkerTaxCollectorActionLive(const CrossCountryRoamerLive *c); /* 0x0048C2B0, type 7 */
void WalkerArchitectActionLive(const CrossCountryRoamerLive *c); /* 0x0048C6A0, type 8 */
