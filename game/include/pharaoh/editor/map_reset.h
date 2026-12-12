#ifndef PHARAOH_EDITOR_MAP_RESET_H
#define PHARAOH_EDITOR_MAP_RESET_H

#include <stdint.h>

#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/scenario/scenario_metadata.h"


typedef struct PharaohEditorMapSize {
    int32_t width;
    int32_t height;
    int32_t grid_width;
    int32_t grid_height;
} PharaohEditorMapSize;

typedef struct PharaohEditorRegionMaskPosition {
    int32_t x;
    int32_t y;
} PharaohEditorRegionMaskPosition;

/* Live view of the loaded region bitmap and the map grid globals. */
typedef struct PharaohEditorRegionMaskState {
    void *const *bitmap_buffer;                       /* 0x00E94DD8 */
    const uint32_t *bitmap_header_tail;               /* 0x00E94DD4, pixel offset */
    const PharaohEditorRegionMaskPosition *positions; /* 0x005E2950 */
    const int32_t *grid_width;                        /* 0x00BCA2D0 */
    const int32_t *grid_height;                       /* 0x00BCA2D4 */
    const int32_t *grid_start;                        /* 0x00BCA2D8 */
    const int32_t *grid_border_size;                  /* 0x00BCA2DC */
    uint32_t *terrain;                                /* 0x00AF598C */
    uint8_t *building_footprints;                     /* 0x00B285CC */
} PharaohEditorRegionMaskState;

typedef struct PharaohEditorMapGrid {
    const int32_t *height;      /* 0x00BCA2D4 */
    const int32_t *row_left;    /* 0x00BC9F24 */
    const int32_t *row_right;   /* 0x00BC9B94 */
    const int32_t *row_offsets; /* 0x00BC9804 */
    int32_t *images;            /* 0x00B7482C */
} PharaohEditorMapGrid;

typedef struct PharaohEditorMapResetState {
    const PharaohEditorMapSize *sizes;
    PharaohScenarioMetadata *metadata;              /* 0x007848D8 */
    PharaohSavedGameGeometry *geometry;             /* 0x00BCA2D0 */
    PharaohEditorMapGrid grid;
    const int32_t *orientation;                     /* 0x00E94E04 */
    int32_t *camera_x;                              /* 0x00BCA2BC */
    int32_t *camera_y;                              /* 0x00BCA2C0 */
    int32_t *map_view_orientation;                  /* 0x00BCA2E0 */
    void (*prepare_rows)(void *user_data);
    void (*prepare_offsets)(void *user_data);
    void (*setup_map)(void *user_data, int32_t orientation,
        int32_t mode); /* 0x00430530 */
    void (*connect_map)(void *user_data, int32_t left, int32_t top,
        int32_t right, int32_t bottom, int32_t first, int32_t second);
    void (*refresh_terrain)(void *user_data);
    void (*refresh_regions)(void *user_data);
    void (*refresh_editor)(void *user_data);
    void (*refresh_images)(void *user_data);
    void (*refresh_edges)(void *user_data);
    void (*refresh_final)(void *user_data);
    void *user_data;
} PharaohEditorMapResetState;

void pharaoh_editor_record_pool_clear(void *records, int32_t *count);
void pharaoh_editor_map_fill_default(PharaohEditorMapGrid *grid);
void pharaoh_editor_apply_region_mask(
    PharaohEditorRegionMaskState *state, int32_t mask_index);
void pharaoh_editor_map_reset(PharaohEditorMapResetState *state,
    int32_t size_index);

#endif
