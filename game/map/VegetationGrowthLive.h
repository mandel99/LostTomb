#pragma once
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"
#include <stdint.h>
#include "scenario/PlayerRecord.h"
typedef struct VegetationGrowthLive {
    /* Player records 0x49D8 bytes apart. */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *rowCount; /* 0x00BCA2D4 */
    const int32_t *rowTile; /* 0x00BC9804 */
    const int32_t *rowBegin; /* 0x00BC9F24 */
    const int32_t *rowEnd; /* 0x00BC9B94 */
    const uint32_t *terrain; /* 0x00AF598C */
    uint8_t *growth; /* 0x00A43EAC */
    /* 4000 entries. */
    int32_t *candidateTiles; /* 0x0096E6B4 */
    uint8_t *waterFound; /* 0x00978D98 */
    uint8_t *waterPresent; /* 0x00978D99 */
    uint8_t *landFound; /* 0x00978D9A */
    uint8_t *landPresent; /* 0x00978D9B */
    const int32_t *landBase; /* 0x00978D88 */
    const int32_t *waterBase; /* 0x00978D8C */
    const int32_t *landExtra; /* 0x00978D90 */
    const int32_t *waterExtra; /* 0x00978D94 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highestBuilding; /* 0x0078D790 */
    RandomGeneratorContext rng; /* D3B364, D3B1C8, D3B1C4 */
    void *user;
    void (*setImage)(void *,int32_t); /* 0x00486600 */
    int32_t (*route)(void *,int32_t,int32_t,const int32_t *,int32_t); /* 0x005190A0 */
} VegetationGrowthLive;
void MapVegetationGrowLive(const VegetationGrowthLive *); /* 004860D0 */
/* Static initializer 0x00486090 of the vegetation search globals. */
typedef struct VegetationSearchGlobals {
    int32_t *landBase; /* 0x00978D88 */
    int32_t *waterBase; /* 0x00978D8C */
    int32_t *landExtra; /* 0x00978D90 */
    int32_t *waterExtra; /* 0x00978D94 */
    uint8_t *waterFound; /* 0x00978D98 */
    uint8_t *waterPresent; /* 0x00978D99 */
    uint8_t *landFound; /* 0x00978D9A */
    uint8_t *landPresent; /* 0x00978D9B */
} VegetationSearchGlobals;
void VegetationSearchStaticInit(const VegetationSearchGlobals *g); /* 0x00486090 */
