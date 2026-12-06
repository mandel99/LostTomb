#ifndef PHARAOH_RENDERING_OVERLAY_TILES_H
#define PHARAOH_RENDERING_OVERLAY_TILES_H

#include <stdint.h>

#include "pharaoh/rendering/city_ground.h"
#include "pharaoh/rendering/overlay_columns.h"

/* Host-bound operations. Building predicates return the native logical value
   (AL or EAX as noted); the draw callbacks are 0x0053E590 and 0x0053F250 on
   receiver 0x00F55BB0. */
typedef struct PharaohOverlayTileOperations {
    void *user_data;
    void (*draw_image)(void *user_data, int32_t image, int32_t x, int32_t y); /* 0x0053E590, receiver 0x00F55BB0 */
    void (*draw_top)(void *user_data, int32_t image, int32_t x, int32_t y);   /* 0x0053F250, receiver 0x00F55BB0 */
    uint8_t (*shows_building)(void *user_data, int32_t building);          /* 0x00431690 AL */
    void (*tile_to_pixel)(void *user_data, int32_t x, int32_t y,
        int32_t *pixel_x, int32_t *pixel_y);                                 /* 0x004F0BA0 */
    uint8_t (*is_farm)(void *user_data, int32_t building);                 /* 0x00488030 AL */
    int32_t (*has_special_service)(void *user_data, int32_t building);     /* 0x00459FF0 */
    uint32_t (*resource_is_permitted)(void *user_data, int32_t building);  /* 0x00459240 */
    uint8_t (*is_floodplain_farm)(void *user_data, int32_t building);      /* 0x00488050 AL */
    void (*update_evolve_text)(void *user_data, int32_t building);         /* 0x00454190 */
    /* 0x00460FB0 receives the address of the caller's building argument. */
    uint8_t (*wharf_needs_boat)(void *user_data, int32_t *building);       /* AL */
    int32_t (*storage_amount)(void *user_data, int32_t building, int32_t resource); /* 0x0045D510 */
    void (*draw_storage_goods)(void *user_data, int32_t building, int32_t tile,
        int32_t x, int32_t y);                                               /* 0x00442280 */
    void (*draw_farm_crops)(void *user_data, int32_t building, int32_t x, int32_t y,
        int32_t top);                                                        /* 0x00488C20 on 0x00BCA350 */
} PharaohOverlayTileOperations;

typedef struct PharaohOverlayTileContext {
    const PharaohCityGroundScan *scan;   /* 0x0070E440 metrics, tile 0x0070E488 */
    const uint32_t *terrain;             /* 0x00AF598C */
    const uint32_t *images;              /* 0x00B7482C */
    const uint8_t *footprints;           /* 0x00B285CC */
    const int16_t *building_ids;         /* 0x00B4E6FC */
    const uint8_t *edges;                /* 0x00B67D1C */
    const uint8_t *random;               /* 0x00ACF85C */
    const int8_t *desirability;          /* 0x00AC2D4C */
    uint8_t *buildings;                  /* 0x007999D8, stride 0x108 */
    const uint8_t *walkers;              /* 0x00BCD600, stride 0x184 */
    const uint8_t *model_workers;        /* 0x00705EB8 DWORD, stride 0x28 by type */
    const int32_t (*image_groups)[2];    /* 0x00F55BB0, base at [group][1] */
    const PharaohTileOffset *size_offsets[5]; /* 0x005D0050/70/B8/138/200, sizes 2..6 */
    const int32_t *edge_kinds;           /* 0x005D267C, 4+9+16+25+36 entries */
    const int32_t (*part_offsets)[2];    /* 0x005D1FF8 */
    const int32_t *view_orientation;     /* 0x00BCA2E0 */
    const uint32_t *overlay;             /* 0x00E94E0C */
    uint32_t *active_image;              /* 0x00D3B5C0 */
    const uint8_t *fertility;            /* 0x00A5D4CC */
    const PharaohOverlayTileOperations *ops;
} PharaohOverlayTileContext;

extern const PharaohTileOffset pharaoh_overlay_tile_offsets[90]; /* 0x005D0050 */
extern const int32_t pharaoh_overlay_edge_kinds[90]; /* 0x005D267C */
extern const int32_t pharaoh_overlay_part_offsets[4][2]; /* 0x005D1FF8 */
extern const int32_t *const pharaoh_overlay_building_types[52]; /* 0x005D25AC */

void pharaoh_overlay_draw_water_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y); /* 0x00431CE0 */
void pharaoh_overlay_draw_water_building(PharaohOverlayTileContext *c, int32_t x, int32_t y,
    uint32_t water_bits, uint8_t top);                                            /* 0x004321A0 */
void pharaoh_overlay_draw_water_top(PharaohOverlayTileContext *c, int32_t x, int32_t y);    /* 0x00432320 */
void pharaoh_overlay_draw_irrigation_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y); /* 0x00432620 */
void pharaoh_overlay_update_building_problems(PharaohOverlayTileContext *c, int32_t building); /* 0x00432920 */
void pharaoh_overlay_draw_building_problems(PharaohOverlayTileContext *c, int32_t building,
    int32_t x, int32_t y, int32_t variant);                                       /* 0x00432D30 */
void pharaoh_overlay_draw_desirability(PharaohOverlayTileContext *c, int32_t x, int32_t y,
    uint8_t top);                                                                 /* 0x00433760 */
void pharaoh_overlay_draw_image_forward(PharaohOverlayTileContext *c, int32_t image,
    int32_t x, int32_t y);                                                        /* 0x00433980 */
void pharaoh_overlay_draw_top_forward(PharaohOverlayTileContext *c, int32_t image,
    int32_t x, int32_t y);                                                        /* 0x004339A0 */
void pharaoh_overlay_draw_desirability_top(PharaohOverlayTileContext *c, int32_t x, int32_t y); /* 0x004339C0 */
/* Goods overlay: storage buildings and houses shade by the amount of `resource`
   (`house_resource` selects the house/0x46 stock word). */
void pharaoh_overlay_draw_goods_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y,
    int32_t resource, int32_t house_resource);                                     /* 0x00434AA0 */
void pharaoh_overlay_draw_fertility_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y); /* 0x00434E10 */
void pharaoh_overlay_draw_fertility_top(PharaohOverlayTileContext *c, int32_t x, int32_t y);    /* 0x00435050 */
/* Building top with the service status icons of DWORD +0x100 (bits 0..13). */
void pharaoh_overlay_draw_building_status_top(PharaohOverlayTileContext *c, int32_t building,
    int32_t x, int32_t y);                                                         /* 0x00435E70 */

#endif
