#pragma once

#include "building/TypeQueries.h"

typedef struct MapHouseWaterContext {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int16_t *buildingIds;  /* 0x00B4E6FC */
    int32_t mapWidth;            /* 0x00BCA2D0 */
    int32_t mapHeight;           /* 0x00BCA2D4 */
    int32_t mapOrigin;           /* 0x00BCA2D8 */
    int32_t *resultX;            /* 0x00D3B4E4 */
    int32_t *resultY;            /* 0x00D3B4E0 */
} MapHouseWaterContext;

/* Complete native0047FD30 owner. Returns0 when a nearby occupied house lacks
 * water,1 when at least one nearby occupied house has water, and2 when none
 * is present. The result coordinates retain the native scan side effects. */
int32_t MapHousesWaterInRadius(
    const MapHouseWaterContext *context,
    int32_t buildingId, int32_t radius);
