#ifndef PHARAOH_MAP_ROAD_NETWORK_H
#define PHARAOH_MAP_ROAD_NETWORK_H

#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/map/road_network_types.h"

enum { PHARAOH_ROAD_GRID_TILES = 51984, PHARAOH_ROAD_QUEUE_SIZE = 1000 };
typedef struct PharaohRoadNetworkContext {
    /* Width, height, start and border. */
    const PharaohSavedGameGeometry *geometry; /* 0x00BCA2D0 */
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int8_t *citizen_routing; /* 0x00EE0C50 */
    uint8_t *regions; /* 0x00A76AEC */
    uint8_t *shades; /* 0x00A69FDC */
    uint32_t region_size; /* 0x0078C400 */
    uint32_t shade_steps; /* 0x0078C404 */
    uint32_t shade; /* 0x0078C408 */
    uint32_t queue_head; /* 0x0078C410 */
    uint32_t queue_tail; /* 0x0078C40C */
    uint32_t scan_tile; /* 0x00BC9768 */
    /* PHARAOH_ROAD_QUEUE_SIZE tiles. */
    uint32_t *queue; /* 0x0078C414 */
} PharaohRoadNetworkContext;

void pharaoh_map_color_road_region(PharaohRoadNetworkContext *c,
    uint32_t tile, uint8_t region);
void pharaoh_city_rebuild_road_networks(PharaohRoadNetworkContext *c);

#endif
