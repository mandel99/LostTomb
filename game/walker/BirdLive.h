#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"
#include "scenario/PlayerRecord.h"
#include "military/FormationRecord.h"

/* Bird flock walker (Pharaoh.exe 0x0049B750, type 68): grazes near its
   herd's gathering tile, flies to a free spot around it and reacts to
   hunters through the shared herd reaction 0x004EB000. */
typedef struct BirdLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    void (*react)(void *,int32_t); /* 0x004EB000 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    int32_t (*findSpot)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004EAB10 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const int32_t (*spotOffsets)[2]; /* 0x005CDB78, 16 pairs */
    RandomGeneratorContext random; /* 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const FormationRecord *formations; /* 0x00BCB9C8, stride 144 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} BirdLive;
void WalkerBirdActionLive(const BirdLive *c); /* 0x0049B750 */
