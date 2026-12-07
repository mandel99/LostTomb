#ifndef PHARAOH_MAP_ROAD_ACCESS_H
#define PHARAOH_MAP_ROAD_ACCESS_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/road_network_types.h"

typedef struct PharaohRoadAccessContext {
    int32_t grid_start; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *building_ids; /* 0x00B4E6FC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint8_t *regions; /* 0x00A76AEC */
    /* The current player's largest road networks are at +0x46AC. */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    const int32_t *ring_offsets; /* 0x005CC9E0 */
    const int32_t *ring_xy; /* 0x005CCE98 */
    int32_t result_x; /* 0x00D3B4E4 */
    int32_t result_y; /* 0x00D3B4E0 */
} PharaohRoadAccessContext;

int32_t pharaoh_map_has_road_access(PharaohRoadAccessContext *c,
    int32_t x, int32_t y, int32_t size);
int32_t pharaoh_map_has_road_access_nearby(PharaohRoadAccessContext *c,
    int32_t x, int32_t y);
int32_t pharaoh_map_has_road_access_temple_complex(PharaohRoadAccessContext *c,
    int32_t x, int32_t y, int32_t orientation);

#endif
