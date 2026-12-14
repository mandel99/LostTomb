#pragma once
#include "building/TypeQueries.h"
#include "walker/RouteClosest.h"
#include "walker/TileChain.h"
#include "runtime/RandomGenerator.h"
typedef struct CriminalTargetLive {
    /* Player records 0x49D8 bytes apart. */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t *count; /* 0x0096E6B0 */
    int32_t *tiles; /* 0x0096E6B4 */
    int32_t *buildingIds; /* 0x00972534 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const ClosestRouteContext *route;
} CriminalTargetLive;
int32_t CriminalFindTarget(const CriminalTargetLive *context,int32_t walkerId); /* 00492650 */
typedef struct CityHealthSweepLive {
    BuildingTypeRecord *buildings;
    const int32_t *highest; /* 0x0078D790 */
    WalkerQueryRecord *walkers;
    WalkerTileChainContext *tileChain;
    int16_t *slotWalkers;
    int32_t *countdown; /* 0x0078D7B0 */
    int32_t *interval; /* 0x0078D7AC */
} CityHealthSweepLive;
void CityHealthSweep(const CityHealthSweepLive *,int32_t); /* 004E7200 */
typedef struct WalkerRandomActionLive {
    const WalkerQueryRecord *walkers;
    const RandomGeneratorContext *random;
    const int32_t *actions; /* 0x005E4EE0, 2 entries */
    void (*apply)(int32_t,int32_t); /* 0x004ECA70 */
} WalkerRandomActionLive;
void WalkerChooseRandomAction(const WalkerRandomActionLive *,int32_t); /* 004ECD40 */
#include "monuments/MonumentLaborerChecks.h"
#include "monuments/LaborerJobFinders.h"
#include "scenario/PlayerRecord.h"
typedef int32_t (*LaborerTombFinder)(void *tomb, int32_t x, int32_t y, int32_t walker);
typedef struct LaborerPriorityLive {
    LaborerDispatchContext *dispatch;
    int32_t (*pyramid)(int32_t,int32_t,int32_t); /* 0x004F0190 */
    /* Small, medium, large and grand royal tomb finders (thiscall on the tomb). */
    LaborerTombFinder tomb[4]; /* 0x00545BE0 0x005590C0 0x00556430 0x0054FB40 */
} LaborerPriorityLive;
int32_t LaborerFindPriorityJob(const LaborerPriorityLive *,int32_t,int32_t,int32_t); /* 004BC1E0 */
typedef struct PyramidRetargetLive {
    WalkerQueryRecord *walkers;
    BuildingTypeRecord *buildings;
    const int32_t *origin; /* 0x00BCA2D8 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    /* 004F3370: adapter MUST preserve full EAX on AL==0, unlike its existing
       uint8_t owner. Do not bind a zero-extending adapter. */
    uint32_t (*findLevelTileEax)(void *,int32_t,int32_t *,int32_t *,uint8_t);
    void *pyramid;
} PyramidRetargetLive;
uint32_t PyramidRetargetWorker(const PyramidRetargetLive *,int32_t); /* 004F4320 */
