#pragma once
#include "building/TypeQueries.h"
#include "map/EntertainerDistances.h"

typedef struct EntertainerDestinationContext {
    WalkerQueryRecord *walkers;        /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highestBuildingId;       /* 0x0078D790 */
    int32_t *smallListCount;                /* 0x0078D7F0 */
    int32_t *candidateCount;                 /* 0x0096E6B0 */
    int32_t *candidateTiles;                 /* 0x0096E6B4, 4000 slots */
    int32_t *candidateBuildings;             /* 0x00972534, 4000 slots */
    const int32_t *gridOrigin;              /* 0x00BCA2D8 */
    const AnimalRoutingContext *routing;
    void *userData;
    int32_t (*addRouteToClosest)(void *, int32_t walkerId,
        const int32_t *tiles, int32_t count); /* 0x004B28F0: 1-based choice */
} EntertainerDestinationContext;
/* 0x00467450 */
int32_t EntertainerDetermineDestination(const EntertainerDestinationContext *c,
    int32_t walkerId);
