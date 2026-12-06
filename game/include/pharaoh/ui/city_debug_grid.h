#ifndef PHARAOH_UI_CITY_DEBUG_GRID_H
#define PHARAOH_UI_CITY_DEBUG_GRID_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/ui/bitmap_font.h"

/* Borrow the actual grids. Signed display loads and saved storage widths are
 * distinct: building_damage aliases the saved WORD sprite/damage grid. */
typedef struct PharaohCityDebugGridValues {
    const int16_t *building_ids;      /* 0x00B4E6FC */
    const int16_t *walker_ids;        /* 0x00B350DC */
    const int16_t *building_damage;   /* 0x00A9CC1C */
    const uint32_t *terrain;          /* 0x00AF598C */
    const uint32_t *images;           /* 0x00B7482C */
    const uint32_t *routing_distance; /* 0x00EED760 */
    const uint32_t *service_visits;   /* 0x00978D9C */
    const uint8_t *bitfields;         /* 0x00B285CC */
    const uint8_t *edges;             /* 0x00B67D1C */
    const uint8_t *canals;            /* 0x00AE8E7C */
    const uint8_t *random;            /* 0x00ACF85C */
    const uint8_t *sprites;           /* 0x00ADC36C */
    const uint8_t *elevation;         /* 0x00AB623C */
    const uint8_t *old_types;         /* 0x00A9010C */
    const uint8_t *soldier_strength;  /* 0x00A835FC */
    const uint8_t *road_network;      /* 0x00A76AEC */
    const uint8_t *road_segment;      /* 0x00A69FDC */
    const int8_t *land_citizen;       /* 0x00EE0C50 */
    const int8_t *land_noncitizen;    /* 0x00EC7630 */
    const int8_t *water;              /* 0x00ED4140 */
    const int8_t *walls;              /* 0x00EBAB20 */
    const int8_t *desirability;       /* 0x00AC2D4C */
} PharaohCityDebugGridValues;

typedef struct PharaohCityDebugGridDrawContext {
    const uint32_t *tile; /* 0x0070E488, actual shared city scan */
    const int32_t *mode; /* 0x00E38E94, actual settings selector */
    const PharaohCityDebugGridValues *grids;
    const PharaohBuildingTypeRecord *buildings;
    const PharaohWalkerQueryRecord *walkers;
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *text;
    char *number_text; /* 0x00E34238, shared 256-byte formatter buffer */
    const int32_t *font_id; /* 0x00F56F84, first image of font 634 */
    const char *suffix; /* 0x0057C048 */
} PharaohCityDebugGridDrawContext;

/* Whole Native0043E420. All28 selector arms use the original widths, signed
 * magnitudes and real canonical children. Unknown modes and zero values draw
 * nothing as in the executable. Required world/font/renderer owners are
 * caller supplied; this function creates no substitute grids or draw calls. */
void pharaoh_city_debug_draw_grid_value(
    const PharaohCityDebugGridDrawContext *,int32_t x,int32_t y);
int32_t pharaoh_city_debug_grid_bound_for_current_mode(
    const PharaohCityDebugGridDrawContext *);

#endif
