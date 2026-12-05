#ifndef PHARAOH_SCENARIO_SCENE_ROUTING_H
#define PHARAOH_SCENARIO_SCENE_ROUTING_H

#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/simulation/flood_simulation.h"

typedef struct PharaohSceneRouting {
    const PharaohSavedGameGeometry *geometry;  /* 0x00BCA2D0: width, height, start, border */
    uint32_t *terrain;                         /* 0x00AF598C */
    const int16_t *building_ids;               /* 0x00B4E6FC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint8_t *tile_direction, *random;    /* 0x00ADC36C 0x00ACF85C */
    uint32_t *images;                          /* 0x00B7482C */
    uint8_t *edges, *footprints;               /* 0x00B67D1C 0x00B285CC */
    /* Routing cost grids, as 0x00516F90, 0x005173A0, 0x00517690 and the
       walls init 0x005178E0 write them. */
    uint8_t *citizen, *noncitizen, *water, *walls; /* 0x00EE0C50 0x00EC7630 0x00ED4140 0x00EBAB20 */
    PharaohFloodTile *const *flood_tiles;      /* 0x00D05720 */
    /* First image of the cleared-building and floodplain image groups. */
    const uint32_t *cleared_building_image, *flood_image_base; /* 0x00F56B8C 0x00F56C34 */
    const int32_t *map_orientation, *city_orientation; /* 0x00BCA2E0 0x00E94E04 */
    uint32_t *buildings_without_id_cleared;    /* 0x00F535BC */
    void *ferry_user_data;
    void (*update_ferry_tiles)(void *user_data, int32_t building,
        uint8_t enabled, int32_t marker); /* 0x0043F060 */
    void (*detach_ferry)(void *user_data, int32_t building); /* 0x004A36B0 */
} PharaohSceneRouting;

/* The native geometry has width+grid_border=228. Arrays include the native
 * border cells, and all referenced building/flood records must be live. */
void pharaoh_map_routing_update_water_rect(
    const uint32_t *terrain, const uint8_t *tile_direction,
    uint8_t *water_routing, int32_t map_origin, int32_t map_width,
    int32_t map_height, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void pharaoh_map_routing_update_land_noncitizen_rect(
    const uint32_t *terrain, const int16_t *building_ids,
    const PharaohBuildingTypeRecord *buildings, uint8_t *routing,
    int32_t map_origin, int32_t map_width, int32_t map_height,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void pharaoh_map_routing_update_citizen_rect(PharaohSceneRouting *c,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint8_t update_links);
void pharaoh_map_routing_initialize_citizen(PharaohSceneRouting *c);
void pharaoh_map_routing_initialize_noncitizen(PharaohSceneRouting *c);
void pharaoh_map_routing_initialize_water(PharaohSceneRouting *c);
void pharaoh_map_routing_initialize_walls(PharaohSceneRouting *c);
void pharaoh_saved_game_bind_route_steps(
    PharaohSavedGameInitializeOperations *operations, PharaohSceneRouting *c);

#endif
