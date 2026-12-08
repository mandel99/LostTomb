#ifndef PHARAOH_PAINT_APPLY_LIVE_H
#define PHARAOH_PAINT_APPLY_LIVE_H
#include "pharaoh/editor/terrain_refresh.h"
#include <stdint.h>
#include <stddef.h>
typedef struct PharaohPaintOffset { int32_t x,y; } PharaohPaintOffset;
_Static_assert(sizeof(PharaohPaintOffset)==8,"brush offset stride");
typedef struct PharaohPaintOperations {
    void *user_data;
    uint8_t (*grid_size_check)(void *,int32_t,int32_t,int32_t); /* 0046F9A0 */
    uint32_t (*water_edge)(void *,int32_t,int32_t); /* 00477D40 */
    int32_t (*water_corner)(void *,int32_t); /* 0047ED60 */
    uint32_t (*terrain_allowed)(void *,uint32_t,int8_t); /* 004EC410 */
    void (*set_river_entry)(void *,int32_t,int32_t,int32_t); /* 004BBD40 */
    void (*clear_building_tiles)(void *,int32_t,int32_t,int32_t); /* 0047C480 */
    void (*delete_building)(void *,int32_t); /* 0046AC10 */
    void (*clear_tile)(void *,int32_t,int32_t); /* 00477960 */
    void (*set_trees)(void *,int32_t,int32_t); /* 004779F0 */
    void (*set_water)(void *,int32_t,int32_t); /* 00477C20 */
    void (*set_rock)(void *,int32_t,int32_t,uint32_t); /* 00477A40 */
    void (*set_dune)(void *,int32_t,int32_t); /* 00477AB0 */
    void (*set_meadow)(void *,int32_t,int32_t); /* 00477B10 */
    void (*set_marsh)(void *,int32_t,int32_t); /* 00477B70 */
    void (*set_floodplain)(void *,int32_t,int32_t); /* 00477BD0 */
    void (*set_canal)(void *,int32_t,int32_t); /* 00477CE0 */
    void (*set_road)(void *,int32_t,int32_t); /* 00477C80 */
    uint8_t (*extend_floodplain)(void *,int32_t,int32_t); /* 00477F70 */
    uint8_t (*remove_blocked)(void *,int32_t,int32_t); /* 00478090 */
    uint8_t (*trim_spurs)(void *,int32_t,int32_t); /* 00478270 */
    void (*rebuild_fertility)(void *,int32_t,int32_t,int32_t,int32_t); /* 00487450 */
    void (*refresh_region)(void *,int32_t,int32_t,int32_t); /* 00477DD0 */
    void (*refresh_fertility)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 00488E90 */
} PharaohPaintOperations;
typedef struct PharaohPaintApplyLive {
    const int32_t *tool; /* 006059E8 */
    const int32_t *brush_size,*tool_kind; /* 00605A34, 00605A30 */
    const int32_t *herd_index,*landing_index,*fishing_index,*invasion_index; /* 00605A1C,20,24,28 */
    const int32_t *width,*height,*grid_origin,*origin_x,*origin_y; /* 00BCA2D0,D4,D8,E8,EC */
    const int32_t *herd_tile; /* 00BCA300 */
    int32_t *selected_tile; /* 00BC9768 */
    const uint32_t *terrain; /* 00AF598C */
    const int16_t *building_ids; /* 00B4E6FC */
    int16_t *entry_xy,*exit_xy,*second_exit_xy; /* 00784C60,64,68 */
    int16_t *invasion_x,*invasion_y; /* 00784BBE, 00784BDE */
    int16_t *fishing_x,*fishing_y; /* 00784B72, 00784B82 */
    int16_t *herd_x,*herd_y; /* 00784B62, 00784B6A */
    int32_t *wide_herd_x,*wide_herd_y; /* 00784CBC, 00784CCC */
    int32_t *landing_x,*landing_y; /* 00784DC0, 00784DCC */
    int16_t *river_entry_xy,*river_exit_xy; /* 00784C8C, 00784C90 */
    const PharaohPaintOffset *offsets; /* 005CC778 */
    const int32_t *immediate_revalidation; /* 00E92E20 */
    const uint8_t *difficulty; /* 00784CB0 */
    uint8_t *pending_revalidation; /* 00BCA30C */
    PharaohEditorTerrainContext *refresh;
    const PharaohPaintOperations *ops;
} PharaohPaintApplyLive;
void pharaoh_editor_paint_apply_live(const PharaohPaintApplyLive *c,int32_t x,int32_t y); /* 00478440 */
#endif
