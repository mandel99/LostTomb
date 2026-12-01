#ifndef PHARAOH_RENDERING_TRIPLE_BUILDING_GHOST_H
#define PHARAOH_RENDERING_TRIPLE_BUILDING_GHOST_H

#include <stdint.h>

typedef struct PharaohTripleGhostOperations {
    void *user_data;
    void (*tile_to_pixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    uint8_t (*outside_map)(void *, int32_t x, int32_t y, int32_t size);           /* 0x0046F9A0 AL */
    void (*draw_image)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*draw_top)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*draw_masked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
} PharaohTripleGhostOperations;

typedef struct PharaohTripleGhostContext {
    const int32_t *tile, *tile_x, *tile_y;      /* 0x00BCA300/0x00BCA304/0x00BCA308 */
    const int32_t *orientation;                 /* 0x00BCA2E0 */
    const uint8_t *players;                     /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;             /* 0x00EAAC28 */
    const uint32_t *terrain;                    /* 0x00AF598C */
    const int32_t *part_size;                   /* 0x005CFCEC */
    const int32_t (*tile_offsets)[36];          /* 0x005CFE10, by orientation/2 */
    const int32_t (*pixel_offsets)[2];          /* 0x005CFCF0 */
    const int32_t *second_offset;               /* 0x005CDFA8, by orientation/2 */
    const int32_t *third_offset;                /* 0x005CDFB8 */
    const int32_t (*step_a)[2];                 /* 0x005D28B4, times tile 2 size */
    const int32_t (*step_b)[2];                 /* 0x005D28D4 */
    const int32_t *extra_a;                     /* 0x005D28F4 */
    const int32_t *extra_b;                     /* 0x005D2904 */
    const int32_t (*tiles_a)[2];                /* 0x007756AC, times tile 3 size */
    const int32_t (*tiles_b)[2];                /* 0x007756CC */
    const int32_t *tile_width2, *tile_height2;  /* 0x0070E458/0x0070E448 */
    const int32_t *tile_width3, *tile_height3;  /* 0x0070E45C/0x0070E44C */
    const int32_t *image_a, *image_b, *image_c; /* 0x00F56D54/0x00F56D5C/0x00F56D64 */
    const int32_t *arrow_image;                 /* 0x00F56BE4 */
    uint16_t *draw_mask;                        /* 0x0070E120 */
} PharaohTripleGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x00441490: ghost of the
   three-part building at the cursor. Any part tile outside the map or with
   terrain & 0xEEFED77F (or an active player WORD +0x433A or treasury below
   -4999) draws the per-tile markers (red 0xFFFFF863); otherwise the three
   parts are drawn with mask 0x1FE3 in the orientation's order. */
void pharaoh_triple_building_ghost_draw(const PharaohTripleGhostContext *c,
    const PharaohTripleGhostOperations *o);

#endif
