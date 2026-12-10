#ifndef PHARAOH_RENDERING_CITY_GROUND_H
#define PHARAOH_RENDERING_CITY_GROUND_H
#include "pharaoh/rendering/city_render.h"
#include "pharaoh/runtime/city_sound.h"

/* Native scan prefix70E440..70E490. Projection cells are a separate buffer. */
typedef struct PharaohCityGroundScan {
    uint32_t tile_y[4], tile_x[4]; /* multiples4,3,2,1 */
    uint32_t visible_rows, visible_columns, reserved_28[3];
    uint32_t camera_row, camera_column, row, column, reserved_44;
    uint32_t tile, start_y, start_x;
} PharaohCityGroundScan;

typedef struct PharaohCityGroundOperations {
    void *user_data;
    void (*draw_image)(void *,int32_t image,int32_t x,int32_t y); /*0053E590 */
    void (*draw_top)(void *,int32_t image,int32_t x,int32_t y); /*0053F250 */
    void (*draw_overlay_27)(void *,int32_t x,int32_t y,uint32_t mode); /*00433760 */
    void (*draw_overlay_28)(void *,int32_t x,int32_t y); /*00434E10 */
    void (*draw_resource_overlay)(void *,int32_t x,int32_t y,uint32_t a,uint32_t b); /*00434AA0 */
    void (*draw_overlay_45)(void *,int32_t x,int32_t y); /*00431CE0 */
    void (*draw_overlay_51)(void *,int32_t x,int32_t y); /*00432620 */
    void (*draw_building_overlay)(void *,int32_t building,int32_t x,int32_t y,uint32_t mode); /*00432D30 */
    void *image_user_data; /* NULL uses user_data for the image callback. */
    void *top_user_data; /* NULL uses user_data for the top callback. */
} PharaohCityGroundOperations;

typedef struct PharaohCityGroundContext {
    PharaohCityGroundScan *scan; /* 0x0070E440 */
    const uint32_t *cells; /* 0x0070E494, 457*231 entries */
    const uint32_t *neighbor_cells; /* 0x0070E0F4, the same cells one row and column earlier */
    const int16_t *building_ids; /* 0x00B4E6FC */
    const int16_t *walker_ids; /* 0x00B350DC */
    uint32_t *images; /* 0x00B7482C */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint8_t *footprints; /* 0x00B285CC */
    const uint8_t *property_flags; /* 0x00B67D1C */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    uint32_t *current_image; /* 0x00D3B5C0 */
    uint32_t *ambient_scores; /* 0x00F55B50, 12 entries */
    uint32_t *ambient_total; /* 0x00F55B84 */
    uint16_t *tint; /* 0x0070E120 */
    const uint32_t *marked_tile; /* 0x006059D0 */
    const uint32_t *advance_animation; /* 0x0070E3C4 */
    const uint32_t *debug_invalid; /* 0x00E38E54 */
    const uint32_t *overlay; /* 0x00E94E0C */
    uint32_t *marked_x; /* 0x0070E3EC */
    uint32_t *marked_y; /* 0x0070E3E8 */
    const uint8_t *alternate_overlay; /* 0x006DE515 */
    const uint32_t *water_image; /* 0x00F56BD4 */
    const uint32_t *water_variant_a; /* 0x00F56D24 */
    const uint32_t *water_variant_b; /* 0x00F57224 */
    const uint32_t *cleared_image; /* 0x00F56BDC */
    const uint32_t *royal_tomb_image; /* 0x00F572EC */
    const int32_t *sweep_countdown; /* 0x0078D7B0 */
    const int32_t *sweep_start; /* 0x0078D7AC */
    const int32_t *building_sound_ids; /* 0x0057C780 */
    const int32_t *sound_suppressed; /* 0x00EA5EA4, current player record */
    PharaohCitySoundViewRecord *sound_views; /* 0x00702900 */
    const PharaohCityGroundOperations *operations;
} PharaohCityGroundContext;

void pharaoh_city_draw_ground(PharaohCityGroundContext *c); /*00430EF0 */
void pharaoh_city_draw_overlay_ground(PharaohCityGroundContext *c); /*004316F0 */
void pharaoh_city_render_bind_ground(PharaohCityRenderOperations *operations,
    PharaohCityGroundContext *ground);
#endif
