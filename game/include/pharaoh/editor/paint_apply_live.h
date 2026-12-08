#ifndef PHARAOH_PAINT_APPLY_LIVE_H
#define PHARAOH_PAINT_APPLY_LIVE_H
#include "pharaoh/editor/terrain_refresh.h"
#include <stdint.h>
#include <stddef.h>
typedef struct PharaohPaintOffset { int32_t x,y; } PharaohPaintOffset;
_Static_assert(sizeof(PharaohPaintOffset)==8,"brush offset stride");
typedef struct PharaohPaintOperations {
    void *user_data;
    uint8_t (*grid_size_check)(void *,int32_t,int32_t,int32_t); /* 0x0046F9A0 */
    uint32_t (*water_edge)(void *,int32_t,int32_t); /* 0x00477D40 */
    int32_t (*water_corner)(void *,int32_t); /* 0x0047ED60 */
    uint32_t (*terrain_allowed)(void *,uint32_t,int8_t); /* 0x004EC410 */
    void (*set_river_entry)(void *,int32_t,int32_t,int32_t); /* 0x004BBD40 */
    void (*clear_building_tiles)(void *,int32_t,int32_t,int32_t); /* 0x0047C480 */
    void (*delete_building)(void *,int32_t); /* 0x0046AC10 */
    void (*clear_tile)(void *,int32_t,int32_t); /* 0x00477960 */
    void (*set_trees)(void *,int32_t,int32_t); /* 0x004779F0 */
    void (*set_water)(void *,int32_t,int32_t); /* 0x00477C20 */
    void (*set_rock)(void *,int32_t,int32_t,uint32_t); /* 0x00477A40 */
    void (*set_dune)(void *,int32_t,int32_t); /* 0x00477AB0 */
    void (*set_meadow)(void *,int32_t,int32_t); /* 0x00477B10 */
    void (*set_marsh)(void *,int32_t,int32_t); /* 0x00477B70 */
    void (*set_floodplain)(void *,int32_t,int32_t); /* 0x00477BD0 */
    void (*set_canal)(void *,int32_t,int32_t); /* 0x00477CE0 */
    void (*set_road)(void *,int32_t,int32_t); /* 0x00477C80 */
    uint8_t (*extend_floodplain)(void *,int32_t,int32_t); /* 0x00477F70 */
    uint8_t (*remove_blocked)(void *,int32_t,int32_t); /* 0x00478090 */
    uint8_t (*trim_spurs)(void *,int32_t,int32_t); /* 0x00478270 */
    void (*rebuild_fertility)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00487450 */
    void (*refresh_region)(void *,int32_t,int32_t,int32_t); /* 0x00477DD0 */
    void (*refresh_fertility)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x00488E90 */
} PharaohPaintOperations;
typedef struct PharaohPaintApplyLive {
    const int32_t *tool; /* 0x006059E8 */
    const int32_t *brush_size; /* 0x00605A34 */
    const int32_t *tool_kind; /* 0x00605A30 */
    const int32_t *herd_index; /* 0x00605A1C */
    const int32_t *landing_index; /* 0x00605A20 */
    const int32_t *fishing_index; /* 0x00605A24 */
    const int32_t *invasion_index; /* 0x00605A28 */
    const int32_t *width; /* 0x00BCA2D0 */
    const int32_t *height; /* 0x00BCA2D4 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const int32_t *origin_x; /* 0x00BCA2E8 */
    const int32_t *origin_y; /* 0x00BCA2EC */
    const int32_t *herd_tile; /* 0x00BCA300 */
    int32_t *selected_tile; /* 0x00BC9768 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *building_ids; /* 0x00B4E6FC */
    int16_t *entry_xy; /* 0x00784C60 */
    int16_t *exit_xy; /* 0x00784C64 */
    int16_t *second_exit_xy; /* 0x00784C68 */
    int16_t *invasion_x; /* 0x00784BBE */
    int16_t *invasion_y; /* 0x00784BDE */
    int16_t *fishing_x; /* 0x00784B72 */
    int16_t *fishing_y; /* 0x00784B82 */
    int16_t *herd_x; /* 0x00784B62 */
    int16_t *herd_y; /* 0x00784B6A */
    int32_t *wide_herd_x; /* 0x00784CBC */
    int32_t *wide_herd_y; /* 0x00784CCC */
    int32_t *landing_x; /* 0x00784DC0 */
    int32_t *landing_y; /* 0x00784DCC */
    int16_t *river_entry_xy; /* 0x00784C8C */
    int16_t *river_exit_xy; /* 0x00784C90 */
    const PharaohPaintOffset *offsets; /* 0x005CC778 */
    const int32_t *immediate_revalidation; /* 0x00E92E20 */
    const uint8_t *difficulty; /* 0x00784CB0 */
    uint8_t *pending_revalidation; /* 0x00BCA30C */
    PharaohEditorTerrainContext *refresh;
    const PharaohPaintOperations *ops;
} PharaohPaintApplyLive;
void pharaoh_editor_paint_apply_live(const PharaohPaintApplyLive *c,int32_t x,int32_t y); /* 0x00478440 */
#endif
