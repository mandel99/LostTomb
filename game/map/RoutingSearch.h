#pragma once

#include <stdint.h>

enum {
    RoutingGridWidth = 228,
    RoutingGridCells = 0xcb10
};

typedef int32_t (*RoutingTileQuery)(void *userData,
    int32_t gridOffset);

typedef struct RoutingSearchState {
    int32_t *distance;              /* 0x00EED760 */
    int32_t *queueItems;           /* 0x00F203A0 */
    const int8_t *landCitizen;     /* 0x00EE0C50 */
    const uint32_t *terrain;        /* 0x00AF598C */
    int32_t gridStart;             /* 0x00BCA2D8 */
    int32_t sourceOffset;          /* 0x00EAE004 */
    int32_t queueHead;             /* 0x00EAE00C */
    int32_t queueTail;             /* 0x00EAE008 */
    int32_t *totalRoutesCalculated; /* 0x00EADFD4, the saved ChunkRouteSearchCount */
    RoutingTileQuery noFightingFriendly; /* 0x0051AFF0 */
    void *userData;
} RoutingSearchState;

int32_t MapRoutingCitizenFindFirstOfAny(
    RoutingSearchState *state, int32_t sourceX, int32_t sourceY,
    const int32_t *targetOffsets, int32_t targetCount);
