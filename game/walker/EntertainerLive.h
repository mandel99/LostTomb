#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Entertainer walker (Pharaoh.exe 0x00490E00, types 15-18 and 105): leaves its
   school across country, walks to the venue the destination search picks and
   performs there, or roams and walks home. */
typedef struct EntertainerLive {
    void *userData;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*crossCountrySetup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*crossCountryAdvance)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*findVenue)(void *,int32_t); /* 0x00467450 */
    void (*updateShowDays)(void *,int32_t); /* 0x00468530 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    uint8_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const WalkerTypeProperties *walkerTypes; /* 0x007090CC */
    const BuildingRecord *buildings; /* 0x007999D8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    /* Fix of an original game bug: road of the home, its road access first and
       a road within the distance as the fallback; NULL keeps roadWithin. */
    int32_t (*homeRoad)(void *,int32_t,int32_t,int32_t,int32_t);
} EntertainerLive;
void WalkerEntertainerActionLive(const EntertainerLive *c); /* 0x00490E00 */
