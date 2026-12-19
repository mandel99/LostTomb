#pragma once

#include "building/TypeQueries.h"
#include "map/RoadNetworkTypes.h"
#include "scenario/PlayerRecord.h"

typedef struct RoadAccessContext {
    int32_t gridStart; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const BuildingRecord *buildings; /* 0x007999D8 */
    const uint8_t *regions; /* 0x00A76AEC */
    /* The current player's largest road networks are at +0x46AC. */
    const CityRecord *players; /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *ringOffsets; /* 0x005CC9E0 */
    const int32_t *ringXy; /* 0x005CCE98 */
    /* The one native result pair, shared with every other map query. */
    int32_t *resultX; /* 0x00D3B4E4 */
    int32_t *resultY; /* 0x00D3B4E0 */
} RoadAccessContext;

int32_t MapHasRoadAccess(RoadAccessContext *c,
    int32_t x, int32_t y, int32_t size);
int32_t MapHasRoadAccessNearby(RoadAccessContext *c,
    int32_t x, int32_t y);
int32_t MapHasRoadAccessTempleComplex(RoadAccessContext *c,
    int32_t x, int32_t y, int32_t orientation);
