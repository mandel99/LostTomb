#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"

/* Carpenter walker (Pharaoh.exe 0x004A7600): roams from its guild until a monument
   job is found, walks onto the monument and works it through the monument helpers. */
typedef struct CarpenterLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*findJob)(void *,int32_t,int32_t,int32_t); /* 0x004BC140 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*resetTravel)(void *,int32_t); /* 0x004F1CB0 */
    void (*pyramidWork)(void *,int32_t,int32_t); /* 0x004EF3A0 */
    void (*sphinxWork)(void *,int32_t,int32_t,int32_t); /* 0x00420130 */
    void (*obeliskWork)(void *,int32_t,int32_t,int32_t); /* 0x004E5D10 */
    void (*sunTempleWork)(void *,int32_t,int32_t,int32_t); /* 0x00541DE0 */
    void (*mausoleumWork)(void *,int32_t,int32_t,int32_t); /* 0x004E0050 */
    void (*caesareumWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x00417940, receiver first */
    void (*lighthouseWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x004E6E70, receiver first */
    void (*libraryWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x0040F0D0, receiver first */
    void (*abuSimbelWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x00401F50, receiver first */
    void (*abuSimbelFind)(void *,void *,int32_t,int32_t,int32_t,int32_t); /* 0x00401ED0, receiver first */
    void (*walkOnRamp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void *caesareum; /* 0x006FD368 */
    void *lighthouse; /* 0x006DE548 */
    void *library; /* 0x006FD5D8 */
    void *abuSimbel; /* 0x006DE650 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F56174 */
    const int32_t *deathImage; /* 0x00F5617C */
    const int32_t *workImage; /* 0x00F56184 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} CarpenterLive;
void WalkerCarpenterActionLive(const CarpenterLive *c); /* 0x004A7600 */

/* Bricklayer walker (Pharaoh.exe 0x004A7EA0, walker type 80): roams from its
   guild 0xB2 until a pyramid or sphinx job is found, then lays blocks. */
typedef struct BricklayerLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*findJob)(void *,int32_t,int32_t,int32_t); /* 0x004BC480 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*resetTravel)(void *,int32_t); /* 0x004F1CB0 */
    void (*templeWork)(void *,int32_t,int32_t,int32_t); /* 0x004EEF10 */
    void (*blockWork)(void *,int32_t,int32_t); /* 0x004EEB60 */
    void (*sphinxWork)(void *,int32_t,int32_t,int32_t); /* 0x00420130 */
    void (*walkOnRamp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void (*selectPiece)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004F0EF0 */
    int32_t (*advanceTravel)(void *,int32_t,int32_t); /* 0x004F1D10 */
    void (*snapToTarget)(void *,int32_t); /* 0x004F2410 */
    int32_t (*crtRandom)(void *); /* 0x00562348 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F56054 */
    const int32_t *deathImage; /* 0x00F5605C */
    const int32_t *workImage; /* 0x00F56064 */
    const int32_t *carryImage; /* 0x00F5606C */
    const int32_t *buildDelay; /* 0x005E4EE8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} BricklayerLive;
void WalkerBricklayerActionLive(const BricklayerLive *c); /* 0x004A7EA0 */

/* Stonemason walker (Pharaoh.exe 0x004A8800, walker type 81): roams from its
   guild 0xB3 until a monument job is found, then cuts stone at the site. */
typedef struct StonemasonLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    int32_t (*findJob)(void *,int32_t,int32_t,int32_t); /* 0x004BC1E0 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*resetTravel)(void *,int32_t); /* 0x004F1CB0 */
    void (*queueSurfaceRefresh)(void *,int32_t); /* 0x004F60D0 */
    void (*publishSurfaceQueue)(void *); /* 0x004F6130 */
    void (*detachFromTile)(void *,int32_t); /* 0x004B5420 */
    void (*attachToTile)(void *,int32_t); /* 0x004B52F0 */
    void (*templeWork)(void *,int32_t,int32_t,int32_t); /* 0x004EEF10 */
    void (*blockWork)(void *,int32_t,int32_t); /* 0x004EEB60 */
    void (*sphinxWork)(void *,int32_t,int32_t,int32_t); /* 0x00420130 */
    void (*obeliskWork)(void *,int32_t,int32_t,int32_t); /* 0x004E5D10 */
    void (*sunTempleWork)(void *,int32_t,int32_t,int32_t); /* 0x00541DE0 */
    void (*mausoleumWork)(void *,int32_t,int32_t,int32_t); /* 0x004E0050 */
    void (*caesareumWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x00417940, receiver first */
    void (*royalTombWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x00547E20, receiver first */
    void (*lighthouseWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x004E6E70, receiver first */
    void (*libraryWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x0040F0D0, receiver first */
    void (*abuSimbelWork)(void *,void *,int32_t,int32_t,int32_t); /* 0x00401F50, receiver first */
    void (*walkOnRamp)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004F04D0 */
    void (*selectPiece)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004F0EF0 */
    void (*arrivePart)(void *,int32_t); /* 0x004F2230 */
    int32_t (*advanceTravel)(void *,int32_t,int32_t); /* 0x004F1D10 */
    void (*snapToTarget)(void *,int32_t); /* 0x004F2410 */
    int32_t (*crtRandom)(void *); /* 0x00562348 */
    void *caesareum; /* 0x006FD368 */
    void *smallTomb; /* 0x006F9320 */
    void *mediumTomb; /* 0x006F5648 */
    void *largeTomb; /* 0x006DE9E0 */
    void *grandTomb; /* 0x006E9188 */
    void *lighthouse; /* 0x006DE548 */
    void *library; /* 0x006FD5D8 */
    void *abuSimbel; /* 0x006DE650 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F5619C */
    const int32_t *deathImage; /* 0x00F561A4 */
    const int32_t *workImage; /* 0x00F561AC */
    const int32_t *carryImage; /* 0x00F561C4 */
    const int32_t *buildDelay; /* 0x005E4EE8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} StonemasonLive;
void WalkerStonemasonActionLive(const StonemasonLive *c); /* 0x004A8800 */
