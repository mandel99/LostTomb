#ifndef PHARAOH_RENDERING_ROTATING_BUILDING_GHOST_H
#define PHARAOH_RENDERING_ROTATING_BUILDING_GHOST_H

#include <stdint.h>

typedef struct PharaohRotatingGhostOperations {
    void *user_data;
    void (*tile_to_pixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    int16_t (*key_state)(void *, int32_t key);                                     /* GetAsyncKeyState (0x0056F1E4) */
    void (*draw_image)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*draw_top)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*draw_masked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
} PharaohRotatingGhostOperations;

typedef struct PharaohRotatingGhostContext {
    const int32_t *tile, *tile_x, *tile_y;      /* 0x00BCA300/0x00BCA304/0x00BCA308 */
    const int32_t *orientation;                 /* 0x00BCA2E0 */
    const int32_t *tool;                        /* 0x006059E8 */
    const uint8_t *building_properties;         /* 0x005D06DC, stride 0x14: size +0, group +8 */
    int32_t *rotation;                          /* 0x00BC9714, 0..15 */
    const int32_t (*image_groups)[2];           /* 0x00F55BB0 */
    const int32_t *rotated_size1, *rotated_size2, *rotated_other; /* 0x00F5730C/0x00F57304/0x00F572FC */
    const uint32_t *editor_active;              /* 0x00605A3C */
    const int32_t *map_width, *map_height;      /* 0x00BCA2D0/0x00BCA2D4 */
    const uint32_t *terrain;                    /* 0x00AF598C */
    const uint8_t *const *flood_tiles;          /* 0x00D05720, BYTE +0x18 */
    const int16_t *walker_ids;                  /* 0x00B350DC */
    const int32_t *part_sizes;                  /* 0x005CFCD4 */
    const int32_t (*tile_offsets)[36];          /* 0x005CFE10, by orientation/2 */
    const int32_t (*pixel_offsets)[2];          /* 0x005CFCF0 */
    const uint8_t *players;                     /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;             /* 0x00EAAC28 */
    const int32_t *arrow_image;                 /* 0x00F56BE4 */
    uint16_t *draw_mask;                        /* 0x0070E120 */
} PharaohRotatingGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x00441F80: ghost of a
   rotatable building. Pressing R advances the rotation (0..15) choosing one
   of four images and a frame; outside the editor the 3-tile map border,
   floodable tiles, other terrain, walkers or a treasury below -4999 show the
   tile markers instead (red 0xFFFFF863). */
void pharaoh_rotating_building_ghost_draw(const PharaohRotatingGhostContext *c,
    const PharaohRotatingGhostOperations *o);

#endif
