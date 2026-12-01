#ifndef PHARAOH_RENDERING_PAIRED_BUILDING_GHOST_H
#define PHARAOH_RENDERING_PAIRED_BUILDING_GHOST_H

#include <stdint.h>

typedef struct PharaohPairedGhostOperations {
    void *user_data;
    void (*tile_to_pixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    void (*draw_image)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*draw_top)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*draw_masked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
} PharaohPairedGhostOperations;

typedef struct PharaohPairedGhostContext {
    const int32_t *tile, *tile_x, *tile_y;      /* 0x00BCA300/0x00BCA304/0x00BCA308 */
    const int32_t *orientation;                 /* 0x00BCA2E0 */
    const int32_t *existing_count;              /* 0x00BCB9B4, limit 6 */
    const uint8_t *players;                     /* 0x00EA1870, stride 0x49D8, treasury +0xC */
    const uint32_t *current_player;             /* 0x00EAAC28 */
    const uint32_t *terrain;                    /* 0x00AF598C */
    const uint8_t *const *flood_tiles;          /* 0x00D05720, BYTE +0x18 */
    const int16_t *walker_ids;                  /* 0x00B350DC */
    const int32_t *part_sizes;                  /* 0x005CFCD4 */
    const int32_t *first_size, *second_size;    /* 0x005D0B50/0x005D0B14 */
    const int32_t (*tile_offsets)[36];          /* 0x005CFE10, by orientation/2 */
    const int32_t (*pixel_offsets)[2];          /* 0x005CFCF0 */
    const int32_t *second_tile_offset;          /* 0x005CDF78, by orientation/2 */
    const int32_t (*second_step_b)[2];          /* 0x005D27E4, times tile 2 width/height */
    const int32_t (*second_step_a)[2];          /* 0x005D2804, times tile 3 width/height */
    const int32_t *second_x_extra;              /* 0x005D2824 */
    const int32_t *tile_width2, *tile_height2;  /* 0x0070E458/0x0070E448 */
    const int32_t *tile_width3, *tile_height3;  /* 0x0070E45C/0x0070E44C */
    const int32_t *base_image;                  /* 0x00F5662C, group 0x14F */
    const int32_t *arrow_image;                 /* 0x00F56BE4 */
    const int32_t *tool;                        /* 0x006059E8 */
    uint16_t *draw_mask;                        /* 0x0070E120 */
} PharaohPairedGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x0043D720: ghost of the
   two-part building at the cursor. Blocked tiles (terrain & 0xEEFFD77F, a
   flood tile with BYTE +0x18 == 0, or a walker; walkers are ignored when the
   first part draws its markers) show the per-tile markers, red (0xFFFFF863)
   also with 6 existing or treasury <= -5000. Otherwise the parts are drawn
   with mask 0x1FE3 back to front by orientation, with the tool variant
   (0x28 +3, 0x2D +4, 0x2C +2). */
void pharaoh_paired_building_ghost_draw(const PharaohPairedGhostContext *c,
    const PharaohPairedGhostOperations *o);

#endif
