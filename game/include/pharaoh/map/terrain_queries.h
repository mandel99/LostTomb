#ifndef PHARAOH_MAP_TERRAIN_QUERIES_H
#define PHARAOH_MAP_TERRAIN_QUERIES_H

#include <stdbool.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/scene_grid.h"
#include "pharaoh/map/tile_adjacency.h"
#include "pharaoh/map/surface_queries.h"
#include "pharaoh/map/moisture.h"
#include "pharaoh/map/water_building_images.h"
#include "pharaoh/map/building_access_queries.h"

typedef struct PharaohFloodTile PharaohFloodTile;



typedef uint32_t (*PharaohMapTerrainPredicate)(
    uint32_t terrain, void *user_data);
typedef int32_t (*PharaohMapRoadAccessQuery)(
    void *user_data, int32_t x, int32_t y, uint32_t orientation);

typedef struct PharaohRoadAccessContext PharaohRoadAccessContext;

int32_t pharaoh_map_has_road_access_granary(
    PharaohRoadAccessContext *context, int32_t x, int32_t y);

int32_t pharaoh_map_region_matches_predicate(
    const PharaohMapTerrainView *map, int32_t x, int32_t y,
    int32_t size, int32_t radius, PharaohMapTerrainPredicate predicate,
    void *user_data, int32_t *result_x, int32_t *result_y);
uint8_t pharaoh_map_general_direction(
    int32_t from_x, int32_t from_y, int32_t to_x, int32_t to_y);



typedef struct PharaohMapRingActorSearch {
    const uint32_t *tile_flags;     /* 0x00AF598C */
    const int16_t *tile_actor_ids;  /* 0x00B350DC */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8; next WORD+8, type BYTE+0xA */
    uint32_t *search_tile;          /* 0x00BC9768 */
    int32_t grid_start;             /* 0x00BCA2D8 */
    int32_t width;                  /* 0x00BCA2D0 */
    int32_t height;                 /* 0x00BCA2D4 */
} PharaohMapRingActorSearch;

typedef int32_t (*PharaohMapRingTileCallback)(
    uint32_t tile, uint32_t context);

int32_t pharaoh_map_ring_actor_search(
    const PharaohMapRingActorSearch *state, int32_t x, int32_t y,
    int32_t kind_count, const uint32_t *kinds, uint32_t flag_mask,
    int32_t *found_x, int32_t *found_y, int32_t remaining_rings,
    int32_t excluded_actor);
int32_t pharaoh_map_ring_actor_state_search(
    const PharaohMapRingActorSearch *state, int32_t x, int32_t y,
    int32_t kind_count, const uint32_t *kinds, uint32_t flag_mask,
    int32_t *found_x, int32_t *found_y, int32_t remaining_rings,
    int32_t excluded_actor, uint32_t action_state,
    int32_t *global_result_y);
int32_t pharaoh_map_spiral_callback_search(
    const PharaohMapRingActorSearch *state, int32_t x, int32_t y,
    int32_t *found_x, int32_t *found_y, int32_t remaining_rings,
    uint32_t callback_context, PharaohMapRingTileCallback callback);

typedef struct PharaohMapWaterSearch { /* as 0x004467A0 reads it */
    const int8_t *water;        /* 0x00ED4140 water routing grid */
    const int16_t *walker_ids;  /* 0x00B350DC */
    int32_t origin;             /* 0x00BCA2D8 */
    int32_t minimum_x;          /* 0x00BCA2E8 */
    int32_t minimum_y;          /* 0x00BCA2EC */
    int32_t maximum_x;          /* 0x00BCA2F0 */
    int32_t maximum_y;          /* 0x00BCA2F4 */
} PharaohMapWaterSearch;

typedef uint32_t (*PharaohMapRingVisitor)(
    uint32_t tile, int32_t x, int32_t y, void *context);

void pharaoh_map_visit_diamond_rings(
    const PharaohMapGridGeometry *geometry, int32_t center_tile,
    int32_t radius, PharaohMapRingVisitor visitor, void *context);
bool pharaoh_map_find_nearest_free_land_tile(
    const PharaohMapGridGeometry *geometry, int32_t map_origin,
    const int8_t *land_routing, const int16_t *building_ids,
    int32_t *x, int32_t *y);

/* The native generator globals 0x0046FC80 drives: the DWORD history ring
   0x00D3B1C8 with its index 0x00D3B1C4, the two shift registers 0x00D3B384
   and 0x00D3B380 (saved chunks 41 and 42), and the six derived cells
   0x00D3B378/74/70 from the first and 0x00D3B36C/68/64 from the second.
   PharaohEventRandomState describes the same cells. */
typedef struct PharaohMapRandomState {
    uint32_t pool[100];     /* 0x00D3B1C8 */
    int32_t pool_index;     /* 0x00D3B1C4 */
    uint32_t iv1;           /* 0x00D3B384 */
    uint32_t iv2;           /* 0x00D3B380 */
    uint32_t random13bit;   /* 0x00D3B378 */
    uint32_t random17bit;   /* 0x00D3B374 */
    uint32_t random115bit;  /* 0x00D3B370 */
    uint32_t random23bit;   /* 0x00D3B36C */
    uint32_t random27bit;   /* 0x00D3B368 */
    uint32_t random215bit;  /* 0x00D3B364 */
} PharaohMapRandomState;

/* Four primary and four secondary scenario entry points. */
typedef struct PharaohConstructionEntryPoints {
    const int16_t *primary_x; /* 0x00784B64 */
    const int16_t *primary_y; /* 0x00784B6C */
    const int32_t *secondary_x; /* 0x00784CC0 */
    const int32_t *secondary_y; /* 0x00784CD0 */
} PharaohConstructionEntryPoints;



/* A non-floodplain flood tile (+0x18 == 0) blocks a dry footprint cell. */
typedef struct PharaohWaterOrientationMap {
    const uint32_t *terrain;                 /* 0x00AF598C */
    const struct PharaohFloodTile *const *flood_tiles; /* 0x00D05720 */
    int32_t origin;                          /* 0x00BCA2D8 */
    int32_t width;                           /* 0x00BCA2D0 */
    int32_t height;                          /* 0x00BCA2D4 */
    int32_t view_orientation;                /* 0x00BCA2E0 */
    const int32_t *footprint_offsets;        /* 0x005CCCEC */
    const int32_t (*orientation_masks)[9];   /* 0x005DBE48 */
    const int32_t (*access_offsets)[2];      /* 0x005DBED8 */
    int32_t *raw_orientation;                /* 0x00BC96D8 */
    int32_t *adjusted_orientation;           /* 0x00BC96DC */
} PharaohWaterOrientationMap;

typedef struct PharaohFerryLandingQueries {
    const int16_t *building_ids; /* 0x00B4E6FC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t origin; /* 0x00BCA2D8 */
    int32_t width; /* 0x00BCA2D0 */
    int32_t height; /* 0x00BCA2D4 */
    int32_t view_orientation; /* 0x00BCA2E0 */
} PharaohFerryLandingQueries;



int32_t pharaoh_map_can_place_road_under_canal(
    const uint32_t *terrain, const int32_t *image_ids,
    int32_t canal_group_first_image, int32_t view_orientation,
    int32_t tile);
void pharaoh_map_routing_update_water_rect(
    const uint32_t *terrain, const uint8_t *tile_direction,
    uint8_t *water_routing, int32_t map_origin, int32_t map_width,
    int32_t map_height, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void pharaoh_map_routing_update_land_noncitizen_rect(
    const uint32_t *terrain, const int16_t *building_ids,
    const PharaohBuildingTypeRecord *buildings, uint8_t *routing,
    int32_t map_origin, int32_t map_width, int32_t map_height,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void pharaoh_editor_tile_set_floodplain(uint32_t *terrain,
    const uint8_t *blocked_tiles, int32_t map_origin,
    int32_t x, int32_t y, int32_t *last_tile, int32_t *terrain_changed);
int32_t pharaoh_map_terrain_has_adjacent_x(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
int32_t pharaoh_map_terrain_has_adjacent_y(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
uint8_t pharaoh_map_tile_is_buildable_for_editor_at(
    const uint32_t *terrain, const int8_t *height_values, int32_t offset);
int32_t pharaoh_map_water_corner_at(
    const uint32_t *terrain, int32_t offset);
int32_t pharaoh_map_diagonal_pair_has_mask(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
uint8_t pharaoh_map_cardinal_neighbor_count(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
uint8_t pharaoh_map_diagonal_neighbor_count(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
int32_t pharaoh_map_pattern_has_water(
    const uint32_t *terrain, int32_t map_origin, int32_t x, int32_t y,
    const int32_t pattern_offsets[][24], int32_t pattern);
int32_t pharaoh_map_pattern_has_mask_4000(
    const uint32_t *terrain, int32_t map_origin, int32_t x, int32_t y,
    const int32_t pattern_offsets[][24], int32_t pattern);
uint8_t pharaoh_construction_venue_pattern(
    int32_t x, int32_t y, int32_t size,
    const uint8_t *const patterns_by_size[4]);

int32_t pharaoh_map_terrain_count_neighbours_matching(
    const uint32_t *terrain, uint32_t required_mask,
    uint32_t forbidden_mask, int32_t offset);
void pharaoh_map_terrain_or_area(PharaohMapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    PharaohMapAreaCursor *cursor);
void pharaoh_map_terrain_and_area(PharaohMapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    PharaohMapAreaCursor *cursor);
void pharaoh_map_terrain_shrub_to_tree(uint32_t *terrain,
    int32_t row_count, const int32_t *row_x_start,
    const int32_t *row_x_end, const int32_t *row_start_offset);
void pharaoh_map_grid_initialize(PharaohMapGridGeometry *geometry,
    int32_t *row_x_start, int32_t *row_x_end,
    int32_t *row_start_offset);
void pharaoh_map_terrain_initialize_outside(
    const PharaohMapGridGeometry *geometry, uint32_t *terrain);
int32_t pharaoh_map_ferry_landing_at(
    const PharaohFerryLandingQueries *map, int32_t x, int32_t y);
int32_t pharaoh_map_is_ferry_landing_at_offset(
    const PharaohFerryLandingQueries *map, int32_t grid_offset);
int32_t pharaoh_map_find_unmarked_tile(
    const uint8_t *marks, int32_t origin, int32_t width, int32_t height,
    int32_t x, int32_t y, int32_t size, int32_t radius,
    int32_t *result_tile, int32_t *result_x, int32_t *result_y);
int32_t pharaoh_map_find_unmarked_tile_within_radius(
    const uint8_t *marks, int32_t origin, int32_t width, int32_t height,
    int32_t x, int32_t y, int32_t size, int32_t maximum_radius,
    int32_t *result_tile, int32_t *result_x, int32_t *result_y);
void pharaoh_map_water_supply_clear_canals(
    const uint32_t *terrain, uint8_t *property_flags,
    uint8_t *canal_water, uint32_t *image_ids,
    const int16_t *building_ids,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t grid_start, int32_t grid_width, int32_t grid_height,
    int32_t grid_border_size, int32_t first_dry_canal_image);
void pharaoh_map_property_init_alternate_terrain(
    const uint8_t *random_values, uint8_t *property_flags,
    uint32_t *image_ids, int32_t row_count,
    const int32_t *row_x_start, const int32_t *row_x_end,
    const int32_t *row_start_offset, int32_t first_grass_image);
void pharaoh_map_terrain_mark_gardens(
    uint32_t *terrain, uint8_t *property_flags,
    uint8_t *overlay_values, const uint32_t *image_ids,
    int32_t row_count, const int32_t *row_x_start,
    const int32_t *row_x_end, const int32_t *row_start_offset,
    int32_t first_garden_image);
void pharaoh_editor_tile_clear(uint32_t *terrain,
    uint8_t *overlay_values, uint8_t *property_flags,
    int16_t *building_ids, int16_t *secondary_ids,
    uint8_t *secondary_values, uint8_t *tile_states,
    int32_t grid_start, int32_t x, int32_t y,
    int32_t *selected_tile, int32_t *changed, int32_t *blocked);
uint32_t pharaoh_editor_tile_deep_water_edge(
    const uint32_t *terrain, int32_t grid_start, int32_t x, int32_t y);

void pharaoh_map_random_init(
    uint8_t random_values[PHARAOH_MAP_GRID_WIDTH * PHARAOH_MAP_GRID_WIDTH],
    PharaohMapRandomState *random);
uint8_t pharaoh_construction_area_has_entry_point(
    const PharaohConstructionEntryPoints *points,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void pharaoh_construction_mark_current_square(
    uint8_t *property_flags, int32_t cursor_offset,
    int32_t footprint_width, int32_t footprint_height,
    const int32_t square_offsets[6][6], int32_t *construction_place_ok);


int32_t pharaoh_map_water_determine_orientation_size3(
    PharaohWaterOrientationMap *map, int32_t x, int32_t y,
    uint8_t rotate_with_view);
bool pharaoh_map_water_find_free_tile(
    const PharaohMapWaterSearch *map, int32_t *x, int32_t *y);

uint32_t pharaoh_map_region_terrain_count_reached(
    const PharaohMapTerrainView *map,int32_t x,int32_t y,int32_t size,
    int32_t radius,uint32_t bits,int32_t required,
    int32_t *result_x,int32_t *result_y);
#endif
