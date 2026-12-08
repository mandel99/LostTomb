#ifndef PHARAOH_MAP_SURFACE_TILES_H
#define PHARAOH_MAP_SURFACE_TILES_H

#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/map/image_context.h"
#include "pharaoh/map/tile_adjacency.h"
#include "pharaoh/map/grid_geometry.h"
#include "pharaoh/map/ring_types.h"
#include "pharaoh/monuments/pyramid_tile_query.h"
#include "pharaoh/simulation/flood_simulation.h"

typedef struct PharaohPyramidTilePlacement {
    uint8_t found;
    uint8_t reserved_01[3];
    uint32_t target_building, missing_type, missing_tile, size;
    uint32_t span, terminal_tile, step, anchor_tile;
} PharaohPyramidTilePlacement;

_Static_assert(sizeof(PharaohPyramidTilePlacement)==36 &&
    offsetof(PharaohPyramidTilePlacement,anchor_tile)==32,
    "native pyramid placement controls EAAE84..EAAEA4");

typedef struct PharaohMapBuildingUndo {
    const PharaohBuildingTypeRecord *live; /* 0x007999D8 */
    PharaohBuildingTypeRecord *backup; /* 0x00BA7888 */
    int16_t *ids; /* 0x00BA746C, 525 WORDs */
    uint32_t *count; /* 0x00BC95F0 */
    uint32_t *available; /* 0x00BC9694 */
} PharaohMapBuildingUndo;

typedef struct PharaohMapSurfaceRenderOperations {
    void *user_data;
    void (*project_tile)(void *user_data,int32_t x,int32_t y,
        int32_t *screen_x,int32_t *screen_y); /* 0x004F0BA0 */
    int32_t (*draw_masked_sprite)(void *user_data,int32_t image,
        int32_t x,int32_t y,uint32_t mask); /* 0x0053F4F0, receiver 0x00F55BB0 */
} PharaohMapSurfaceRenderOperations;

typedef struct PharaohMapSurfaceContext {
    PharaohMapTerrainView *map;
    const PharaohMapGridGeometry *geometry; /* C copy: size BCA2D0/BCA2D4, diamond BCA2E8..BCA2FC */
    const int32_t *border_size; /* 0x00BCA2DC */
    int32_t *orientation; /* 0x00BCA2E0 */
    const uint32_t *building_orientation; /* 0x00E94E04 */
    const uint32_t *editor_active, *force_paved_roads; /* 0x00605A3C 0x00978D74 */
    const int16_t *scenario_entry_x, *scenario_entry_y, *scenario_exit_x, *scenario_exit_y;  /* 0x00784C64 0x00784C66 0x00784C68 0x00784C6A */
    int32_t *entry_x, *entry_y, *exit_x, *exit_y, *entry_tile, *exit_tile; /* 0x00BCA318 0x00BCA31C 0x00BCA320 0x00BCA324 0x00BC96C4 0x00BC96C0 */
    PharaohMapImageContextRecord *water_context; /* 0x005CA658, 48 rows */
    PharaohMapImageContextRecord *bank_context; /* 0x005CAC58, 8 groups of 24 rows */
    PharaohMapImageContextRecord *paved_road_context; /* 0x005CC378, 48 rows */
    PharaohMapImageContextRecord *dirt_road_context; /* 0x005CC268, 17 rows */
    const int32_t *row_x_start, *row_x_end, *row_start_offset; /* 0x00BC9F24 0x00BC9B94 0x00BC9804 */
    const int8_t *height_values; /* 0x00AC2D4C */
    int32_t *area_x, *area_y; /* 0x00D3B4E4 0x00D3B4E0 */
    int32_t *area_offset; /* 0x00BC9768 */
    uint32_t *channels_refresh_pending; /* 0x00BCA328 */
    PharaohMapImageContextRecord *fault_context; /* 0x005CBEA8, 17 rows */
    /* Native terrain0x4000 wall tables; retain the earlier field aliases. */
    union { PharaohMapImageContextRecord *canal_context, *wall_context; }; /* 0x005CB9D8, 48 rows */
    union { PharaohMapImageContextRecord *flood_canal_context, *wall_gatehouse_context; }; /* 0x005CBCD8, 15 rows */
    PharaohMapImageContextRecord *channel_context; /* 0x005CC678, 16 rows */
    uint32_t *current_tile, *adjacent; /* 0x00BC9768 0x00BC97C0 */
    int32_t *scan_x, *scan_y; /* 0x00BC9764 0x00BC9760 */
    uint32_t *image_ids; /* 0x00B7482C */
    uint8_t *property_flags, *edge_flags, *canal_water; /* 0x00B285CC 0x00B67D1C 0x00AE8E7C */
    uint8_t *fertility; /* 0x00A509BC */
    const uint8_t *variation_tag, *meadow_value, *random; /* 0x00A43EAC 0x00A5D4CC 0x00ACF85C */
    const int16_t *climate; /* 0x00784CB0, low BYTE */
    uint8_t *water_revalidation_pending; /* 0x00BCA30C */
    int16_t *building_ids; /* 0x00B4E6FC */
    const int16_t *blocked_grid; /* 0x00B350DC native WORD grid, zero test only */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohFloodTile *const *flood_tiles; /* 0x00D05720 */
    const PharaohSpriteGroupRecord *groups; /* 0x00F55BB0 */
    const PharaohMapTileAreaOffset (*footprints)[6]; /* 0x005CC8C0 */
    uint32_t *placement_failed; /* 0x00BC9734 */
    PharaohMapImageContextRecord *floodplain_edges; /* 0x005CBFB8, 26 mutable 16-byte records */
    PharaohMapImageSelection *selection; /* 0x00BC9740 */
    const PharaohRingOffsetTables *rings; /* 0x0070BAAC */
    const int16_t *distance_offsets; /* 0x0070C8EC, 624 native WORD offsets */
    const int32_t *sweep_countdown, *sweep_start; /* 0x0078D7B0 0x0078D7AC */
    const uint32_t *pyramid_style; /* 0x005E4EF4 */
    const PharaohPyramidSpecialStageTable *pyramid_regular, *pyramid_style_five; /* 0x005F6CD0 0x005F6D58 */
    uint32_t *pyramid_queue_count;  /* 0x00EAAF64 */
    uint32_t *pyramid_queue;        /* 0x00EAAC30, four roots */
    const uint32_t *pyramid_stage3_offset; /* 0x00EAAF60 */
    const int32_t *pyramid_complex_offsets; /* 0x005F5D08 */
    PharaohPyramidTilePlacement *pyramid_placement; /* 0x00EAAE84 */
    PharaohMapBuildingUndo *undo;
    uint32_t *snapshot_calls; /* 0x00BC971C */
    const int32_t *preview_count; /* 0x005CFCDC */
    const int32_t (*preview_offsets)[2]; /* 0x005CFCF0 */
    const PharaohMapSurfaceRenderOperations *render; /*required for mode1 */
} PharaohMapSurfaceContext;

void pharaoh_map_place_region_images(PharaohMapSurfaceContext *c,
    int32_t building,int32_t x,int32_t y,int32_t width,int32_t height,
    uint32_t image,uint32_t flags);
int32_t pharaoh_map_empty_rectangle_fits(PharaohMapSurfaceContext *c,
    int32_t x,int32_t y,int32_t width,int32_t height,int32_t mask,
    int32_t required_image,uint8_t allow_floodplain);
void pharaoh_map_refresh_empty_region(PharaohMapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1,
    uint8_t preserve_clear,uint8_t exact_rectangle);
void pharaoh_map_refresh_trees(PharaohMapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_refresh_meadow(PharaohMapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_set_tree_image(PharaohMapSurfaceContext *c,
    int32_t x,int32_t y,int32_t set);
void pharaoh_map_set_meadow_image(PharaohMapSurfaceContext *c,
    int32_t x,int32_t y,int32_t set);
void pharaoh_map_set_vegetation_image(PharaohMapSurfaceContext *c,uint32_t tile);
uint8_t pharaoh_map_ring_is_wooded(PharaohMapSurfaceContext *c,
    int32_t x,int32_t y,int32_t ring);
void pharaoh_pyramid_queue_surface_refresh(PharaohMapSurfaceContext *c,int32_t building);
void pharaoh_pyramid_publish_surface_queue(PharaohMapSurfaceContext *c);
uint8_t pharaoh_pyramid_set_construction_tile_image(PharaohMapSurfaceContext *c,
    int32_t building,uint32_t tile,int32_t stage,uint8_t action);
void pharaoh_pyramid_map_segment_update(PharaohMapSurfaceContext *c,
    int32_t x,int32_t y,int32_t mode,uint32_t mask);
uint32_t pharaoh_map_building_undo_capture(PharaohMapBuildingUndo *c,int32_t building);


void pharaoh_map_refresh_surrounding_empty(PharaohMapSurfaceContext *c,int32_t x,int32_t y,int32_t size);
void pharaoh_map_place_surface_square(PharaohMapSurfaceContext *c,uint16_t building,
    int32_t x,int32_t y,int32_t width,int32_t height,uint32_t image,uint32_t flags);
void pharaoh_map_refresh_gardens(PharaohMapSurfaceContext *c);
void pharaoh_map_refresh_rocks(PharaohMapSurfaceContext *c);
void pharaoh_map_refresh_dunes(PharaohMapSurfaceContext *c);
void pharaoh_map_refresh_canals(PharaohMapSurfaceContext *c);
void pharaoh_map_refresh_paved_region(PharaohMapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t clear);
void pharaoh_map_refresh_channel_region(PharaohMapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t refresh);
void pharaoh_map_adjacent_channel_flags(PharaohMapSurfaceContext *c);
void pharaoh_map_adjacent_add_channel_side(PharaohMapSurfaceContext *c,
    int32_t direction,uint32_t *count);
void pharaoh_map_set_fault_image(PharaohMapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void pharaoh_map_refresh_faults(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_set_rubble_image(PharaohMapSurfaceContext *c,int32_t x,int32_t y);
void pharaoh_map_refresh_rubble(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_set_channel_image(PharaohMapSurfaceContext *c,int32_t full);
void pharaoh_map_update_channel_images(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);


void pharaoh_map_update_entry_exit_flags(PharaohMapSurfaceContext *c,int32_t remove);
void pharaoh_map_refresh_floodplain(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_set_floodplain_image(PharaohMapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void pharaoh_map_refresh_marshland(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_set_marshland_image(PharaohMapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void pharaoh_map_refresh_water(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t expand);
void pharaoh_map_set_water_image(PharaohMapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void pharaoh_map_update_deepwater(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_shrink_deepwater_around(PharaohMapSurfaceContext *c,int32_t x,int32_t y);
void pharaoh_map_refresh_roads(PharaohMapSurfaceContext *c);
void pharaoh_map_refresh_road_region(PharaohMapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void pharaoh_map_set_road_image(PharaohMapSurfaceContext *c);
void pharaoh_map_adjacent_add_gatehouse_flags(PharaohMapSurfaceContext *c);
void pharaoh_map_refresh_all_tiles(PharaohMapSurfaceContext *c);

#endif
