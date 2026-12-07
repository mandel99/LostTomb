#ifndef PHARAOH_MAP_WATER_BUILDING_IMAGES_H
#define PHARAOH_MAP_WATER_BUILDING_IMAGES_H
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/map/tile_adjacency.h"
#include "pharaoh/rendering/water_lift_image.h"

typedef struct PharaohMapSquareCell {
    int32_t grid_offset;
    uint8_t image_offset;
} PharaohMapSquareCell;

typedef struct PharaohBuildingFootprintMap {
    uint32_t *terrain; /* 0x00AF598C */
    int16_t *building_ids; /* 0x00B4E6FC */
    uint8_t *property_flags; /* 0x00B285CC */
    uint32_t *image_ids; /* 0x00B7482C */
    uint8_t *tile_states; /* 0x00B67D1C */
    int32_t origin; /* 0x00BCA2D8 */
    int32_t width; /* 0x00BCA2D0 */
    int32_t height; /* 0x00BCA2D4 */
    int32_t view_orientation; /* 0x00E94E04 */
    int32_t *placement_error; /* 0x00BC9734 */
    int32_t *cursor_offset; /* 0x00BC9768 */
    const PharaohMapSquareCell (*square_cells)[6]; /* 0x005CC8C0 */
} PharaohBuildingFootprintMap;

void pharaoh_map_building_tiles_add_water_size2(
    PharaohBuildingFootprintMap *map, int16_t building_id,
    int32_t x, int32_t y, uint32_t image_id);
void pharaoh_map_building_tiles_add_water_size3(
    PharaohBuildingFootprintMap *map, int16_t building_id,
    int32_t x, int32_t y, uint32_t image_id);
int32_t pharaoh_map_terrain_2x2_is_flooded(
    PharaohFloodTile *const *flood_tiles, int32_t map_origin,
    int32_t x, int32_t y);
int32_t pharaoh_map_building_is_flooded(
    PharaohFloodTile *const *flood_tiles, int32_t map_origin,
    const PharaohBuildingTypeRecord *buildings, int32_t building_id);
void pharaoh_map_update_water_lift_image(PharaohMapSurfaceContext *surface,
    PharaohBuildingFootprintMap *map, PharaohWaterLiftImageState *state,
    int32_t building);
void pharaoh_map_bind_water_footprint(PharaohBuildingFootprintMap *map,
    PharaohMapSurfaceContext *surface);
/* Terrain 0x00AF598C, buildings 0x007999D8, offsets 0x005CD6C8 (0x00487E60). */
uint32_t pharaoh_map_water_lift_has_intake(const uint32_t *terrain,
    const PharaohBuildingTypeRecord *buildings,const int32_t offsets[8],
    int32_t building);

/* Inputs of the water-supply image refresh 0x00467310. */
typedef struct PharaohWaterSupplyImageContext {
    PharaohBuildingTypeRecord *buildings;
    const PharaohMapTerrainView *map;
    PharaohMapSurfaceContext *surface;
    const int8_t *desirability;     /* 0x00AC2D4C */
    const int32_t *image_base;      /* 0x00F56644 */
} PharaohWaterSupplyImageContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_water_supply_update_image(PharaohWaterSupplyImageContext *c,
    int32_t building_id);                                                   /* 0x00467310 */
uint8_t pharaoh_map_canal_with_road_image(const uint32_t *tile_images,
    const int32_t *canal_image_base, const uint32_t *terrain,
    const int8_t *height_values, int32_t offset);                           /* 0x0051C460 */
#endif
