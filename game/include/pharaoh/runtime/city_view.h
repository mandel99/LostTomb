#ifndef PHARAOH_RUNTIME_CITY_VIEW_H
#define PHARAOH_RUNTIME_CITY_VIEW_H

#include <stddef.h>
#include <stdint.h>
#include "pharaoh/map/grid_geometry.h"

enum {
    PHARAOH_CITY_MAP_WIDTH = 228,
    PHARAOH_CITY_MAP_HEIGHT = 228,
    PHARAOH_CITY_MAP_CELL_COUNT =
        PHARAOH_CITY_MAP_WIDTH * PHARAOH_CITY_MAP_HEIGHT,
    PHARAOH_CITY_PROJECTION_WIDTH = 457,
    PHARAOH_CITY_PROJECTION_HEIGHT = 231,
    PHARAOH_CITY_PROJECTION_CELL_COUNT =
        PHARAOH_CITY_PROJECTION_WIDTH * PHARAOH_CITY_PROJECTION_HEIGHT,
    PHARAOH_CITY_TILE_WIDTH = 58,
    PHARAOH_CITY_TILE_HEIGHT = 30,
    PHARAOH_CITY_VIEW_TOP = 30
};

/* Native viewport block 0x0070E430..0x0070E493 in its original order.
 * 004303A0 stores the screen origin twice: the left/top rectangle copies and
 * the screen_x/screen_y pair the pixel queries read. */
typedef struct PharaohCityViewportGeometry {
    int32_t screen_bottom;        /* 0x0070E430 */
    int32_t screen_top;           /* 0x0070E434 */
    int32_t screen_right;         /* 0x0070E438 */
    int32_t screen_left;          /* 0x0070E43C */
    int32_t tile_double_height;   /* 0x0070E440 */
    int32_t tile_height_and_half; /* 0x0070E444 */
    int32_t tile_height;          /* 0x0070E448 */
    int32_t tile_half_height;     /* 0x0070E44C */
    int32_t tile_double_width;    /* 0x0070E450 */
    int32_t tile_width_and_half;  /* 0x0070E454 */
    int32_t tile_width;           /* 0x0070E458 */
    int32_t tile_half_width;      /* 0x0070E45C */
    int32_t height_tiles;         /* 0x0070E460 */
    int32_t width_tiles;          /* 0x0070E464 */
    int32_t maximum_camera_x;     /* 0x0070E468 */
    int32_t map_height;           /* 0x0070E46C */
    int32_t map_width;            /* 0x0070E470 */
    int32_t rendered_camera_y;    /* 0x0070E474 */
    int32_t rendered_camera_x;    /* 0x0070E478 */
    int32_t scan_row;             /* 0x0070E47C */
    int32_t scan_column;          /* 0x0070E480 */
    int32_t grid_origin;          /* 0x0070E484 */
    int32_t scan_tile;            /* 0x0070E488 */
    int32_t screen_y;             /* 0x0070E48C */
    int32_t screen_x;             /* 0x0070E490 */
} PharaohCityViewportGeometry;
_Static_assert(sizeof(PharaohCityViewportGeometry) == 0x64,
    "native viewport block 0x0070E430..0x0070E493");

/* Native projection block 0x0070E40C: lookup header, viewport, then the
 * 457x231 cell table at 0x0070E494. The extents are stored maximum first. */
typedef struct PharaohCityProjectionLookup {
    int32_t map_width;            /* 0x0070E40C */
    int32_t map_height;           /* 0x0070E410 */
    int32_t map_origin_x;         /* 0x0070E414 */
    int32_t map_origin_y;         /* 0x0070E418 */
    int32_t orientation;          /* 0x0070E41C */
    int32_t projected_maximum_x;  /* 0x0070E420 */
    int32_t projected_maximum_y;  /* 0x0070E424 */
    int32_t projected_minimum_x;  /* 0x0070E428 */
    int32_t projected_minimum_y;  /* 0x0070E42C */
    PharaohCityViewportGeometry viewport; /* 0x0070E430 */
    int32_t cells[PHARAOH_CITY_PROJECTION_CELL_COUNT]; /* 0x0070E494 */
} PharaohCityProjectionLookup;
_Static_assert(offsetof(PharaohCityProjectionLookup, viewport) == 0x24 &&
    offsetof(PharaohCityProjectionLookup, cells) == 0x88,
    "native projection block 0x0070E40C");

/* The view state points at the native globals. The camera is the rendered
 * camera the queries read; 004DE080 clamps the saved camera BCA2BC/BCA2C0. */
typedef struct PharaohCityViewState {
    PharaohCityViewportGeometry *viewport; /* 0x0070E430 */
    int32_t *visible_minimum_x;   /* 0x00E94DD0 */
    int32_t *visible_minimum_y;   /* 0x00E94DC8 */
    int32_t *visible_maximum_x;   /* 0x00E94DCC */
    int32_t *visible_maximum_y;   /* 0x00E94DC4 */
    int32_t *camera_x;            /* 0x0070E478 */
    int32_t *camera_y;            /* 0x0070E474 */
    uint8_t *redraw_requested;    /* 0x00E38DCA */
    const int32_t *orientation;   /* 0x00BCA2E0 */
    /* 0x0070E478/0x0070E474 when camera_x/camera_y hold the saved camera
       0x00BCA2BC/0x00BCA2C0: 004303A0 resets only these. NULL: camera_x/y. */
    int32_t *rendered_camera_x;   /* 0x0070E478 */
    int32_t *rendered_camera_y;   /* 0x0070E474 */
} PharaohCityViewState;

typedef struct PharaohCityViewContext {
    PharaohCityViewState *state;
    PharaohCityProjectionLookup *projection; /* 0x0070E40C */
    const int32_t *map_image_grid;         /* 0x00B7482C */
    const PharaohCityMapBounds *map_bounds; /* 0x00BCA2E8 */
    int32_t invalid_tile_offset_seed;      /* 0x00F56B44 */
    int32_t screen_width;                  /* 0x00E38DB0 */
    int32_t debug_extra_camera_bounds_enabled; /* 0x006FDC50 */
    const int32_t *event_54_suppress_flood; /* historic name: the editor DWORD 0x00605A3C */
    uint32_t *scroll_requested;            /* 0x00E38DCC camera-scroll request */
} PharaohCityViewContext;

typedef struct PharaohCityPixelHit {
    int32_t grid_offset;
    int32_t vertical_edge;
    int32_t horizontal_edge;
    int32_t projected_row;
    int32_t projected_column;
} PharaohCityPixelHit;

void pharaoh_city_view_set_viewport(PharaohCityViewState *state,
                                    int32_t map_width, int32_t map_height,
                                    int32_t screen_x, int32_t screen_y,
                                    int32_t width_tiles,
                                    int32_t height_tiles,
                                    int32_t tile_width,
                                    int32_t tile_height);
void pharaoh_city_view_projection_reset(PharaohCityViewContext *context);
void pharaoh_city_view_calculate_lookup(PharaohCityViewContext *context,
                                        int32_t orientation);
int32_t pharaoh_city_view_get_viewport_width_tiles(
    const PharaohCityViewState *state);
int32_t pharaoh_city_view_get_viewport_height_tiles(
    const PharaohCityViewState *state);
int32_t pharaoh_city_view_width_tiles(const PharaohCityViewState *state);
int32_t pharaoh_city_view_height_tiles(const PharaohCityViewState *state);
int32_t pharaoh_city_view_grid_offset_is_outside_map(
    const PharaohCityViewContext *context, int32_t grid_offset);
void pharaoh_city_view_set_viewport_without_sidebar(
    PharaohCityViewContext *context);
void pharaoh_city_view_set_viewport_with_sidebar(
    PharaohCityViewContext *context);
void pharaoh_city_view_set_editor_viewport(PharaohCityViewContext *context);
void pharaoh_city_view_calculate_map_bounds(PharaohCityViewContext *context);
void pharaoh_city_view_check_camera_boundaries(PharaohCityViewContext *context);
int32_t pharaoh_city_view_relative_direction(
    int32_t direction, int32_t orientation);
int32_t pharaoh_city_view_get_viewport_width_pixels(
    const PharaohCityViewState *state);
void pharaoh_city_view_grid_offset_to_xy_view(
    const PharaohCityProjectionLookup *projection, int32_t grid_offset,
    int32_t *view_x, int32_t *view_y);
int32_t pharaoh_city_view_pixels_to_grid_offset(
    const PharaohCityViewState *state,
    const PharaohCityProjectionLookup *projection,
    PharaohCityPixelHit *hit, int32_t x, int32_t y);
int32_t pharaoh_city_view_mouse_to_grid_offset(
    const PharaohCityViewState *state,
    const PharaohCityProjectionLookup *projection,
    PharaohCityPixelHit *hit, int32_t mouse_x, int32_t mouse_y);
void pharaoh_minimap_calculate_projection_origin(
    const PharaohCityViewState *state,
    const PharaohCityProjectionLookup *projection,
    int32_t width, int32_t height,
    int32_t *origin_x, int32_t *origin_y);
void pharaoh_city_view_tile_from_screen(
    const int32_t *orientation /* 0x00BCA2E0 */,
    const int32_t *map_origin_x /* 0x0070E414 */,
    const int32_t *map_origin_y /* 0x0070E418 */,
    int32_t x,int32_t y,int32_t *row,int32_t *column); /* 004F0AB0 */
void pharaoh_city_view_tile_to_pixel(
    const PharaohCityViewState *state,
    const PharaohCityProjectionLookup *projection,
    const PharaohCityMapBounds *bounds,int32_t x,int32_t y,
    int32_t *pixel_x,int32_t *pixel_y); /* 004F0BA0 */

#endif
