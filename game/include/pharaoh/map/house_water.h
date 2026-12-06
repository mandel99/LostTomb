#ifndef PHARAOH_MAP_HOUSE_WATER_H
#define PHARAOH_MAP_HOUSE_WATER_H

#include "pharaoh/building/type_queries.h"

typedef struct PharaohMapHouseWaterContext {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int16_t *building_ids;  /* 0x00B4E6FC */
    int32_t map_width;            /* 0x00BCA2D0 */
    int32_t map_height;           /* 0x00BCA2D4 */
    int32_t map_origin;           /* 0x00BCA2D8 */
    int32_t *result_x;            /* 0x00D3B4E4 */
    int32_t *result_y;            /* 0x00D3B4E0 */
} PharaohMapHouseWaterContext;

/* Complete native0047FD30 owner. Returns0 when a nearby occupied house lacks
 * water,1 when at least one nearby occupied house has water, and2 when none
 * is present. The result coordinates retain the native scan side effects. */
int32_t pharaoh_map_houses_water_in_radius(
    const PharaohMapHouseWaterContext *context,
    int32_t building_id, int32_t radius);

#endif
