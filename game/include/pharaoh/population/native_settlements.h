#ifndef PHARAOH_POPULATION_NATIVE_SETTLEMENTS_H
#define PHARAOH_POPULATION_NATIVE_SETTLEMENTS_H

#include <stdint.h>

/* Native state of 0x0046D480, which turns map native-hut images into
   buildings (huts 0x58, meeting places 0x59, crops 0x5D) and links each hut
   to the nearest meeting place. */
typedef struct PharaohNativeSettlementContext {
    uint8_t *buildings;               /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;  /* 0x0078D790 */
    const uint32_t *terrain;          /* 0x00AF598C */
    int16_t *building_ids;            /* 0x00B4E6FC */
    int32_t *images;                  /* 0x00B7482C */
    const uint8_t *tile_variant;      /* 0x00ACF85C */
    const int32_t *map_width;         /* 0x00BCA2D0 */
    const int32_t *map_height;        /* 0x00BCA2D4 */
    const int32_t *grid_start;        /* 0x00BCA2D8 */
    const int32_t *grid_row_skip;     /* 0x00BCA2DC */
    const int32_t *map_editor_mode;   /* 0x00605A3C */
    const int32_t *hut_image;         /* 0x00784CA4 */
    const int32_t *meeting_image;     /* 0x00784CA8 */
    const int32_t *crops_image;       /* 0x00784CAC */
    const int32_t *native_group;      /* 0x00F569D4 */
    const int32_t *crops_group;       /* 0x00F565DC */
    uint8_t *players;                 /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;   /* 0x00EAAC28 */
    int32_t *meeting_count;           /* 0x0078D7F0 */
    int32_t *meeting_scan_count;      /* 0x0078D7F4 */
    int16_t *meeting_ids;             /* 0x0078D9A8, 500 WORDs */
    int32_t *distance_x, *distance_y; /* 0x00D3B4FC / 0x00D3B4F8 */
    void *user;
    void (*clear_tiles)(void *user, int32_t building_id, int32_t x, int32_t y);  /* 0x0047C480 */
    int32_t (*allocate)(void *user, uint32_t player, int32_t type, int32_t x, int32_t y,
        int32_t a, int32_t b);                                                   /* 0x0046A400 */
    void (*land_mark)(void *user, int32_t x, int32_t y, int32_t size, int32_t radius);   /* 0x00482A90 */
    void (*land_unmark)(void *user, int32_t x, int32_t y, int32_t size, int32_t radius); /* 0x00482B50 */
} PharaohNativeSettlementContext;

void pharaoh_native_settlements_build(PharaohNativeSettlementContext *c);

#endif
