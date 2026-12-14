#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Fireman walker (Pharaoh.exe 0x0048DED0, type 10): roams from its fire
   station and, when the fire dispatch 0x0048E5E0 sends it, walks to a burning
   ruin and douses it until the ruin is gone. */
typedef struct FiremanLive {
    void *userData;
    int32_t (*dispatchToFire)(void *,int32_t); /* 0x0048E5E0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    int32_t (*moveCrossCountry)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*patrol)(void *,int32_t); /* 0x004B1DF0 */
    void (*roamUpdate)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*crossCountrySetup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    void (*playSound)(void *,int32_t); /* 0x0047D350 */
    int32_t (*directionTo)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CBA0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    int32_t *distanceX; /* 0x00D3B4FC */
    int32_t *distanceY; /* 0x00D3B4F8 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} FiremanLive;
void WalkerFiremanActionLive(const FiremanLive *c); /* 0x0048DED0 */
