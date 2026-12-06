#ifndef PHARAOH_RENDERING_FERRY_GHOST_H
#define PHARAOH_RENDERING_FERRY_GHOST_H

#include <stdint.h>

typedef struct PharaohFerryGhostOperations {
    void *user_data;
    void (*tile_to_pixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    int32_t (*water_orientation)(void *, int32_t x, int32_t y, uint32_t rotate, uint8_t allow); /* 0x0047CC70 */
    int32_t (*is_landing)(void *, int32_t tile);                                   /* 0x00486CF0 */
    uint32_t (*shore_pattern)(void *, int32_t x, int32_t y, int32_t flags);        /* 0x0047CBD0 */
    uint32_t (*route_valid)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t layout,
        int32_t orientation, int32_t wanted, uint32_t *path, int32_t *count);      /* 0x00486A30 */
    void (*draw_image)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*draw_top)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*draw_masked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
    void (*prepare_first_landing)(void *, int32_t x, int32_t y, int32_t flags);     /* 0x0047F3E0 */
    void (*mark_route)(void *, int32_t a, int32_t b);                              /* 0x0043DD70 */
} PharaohFerryGhostOperations;

typedef struct PharaohFerryGhostContext {
    const int16_t *building_ids;          /* 0x00B4E6FC */
    const uint8_t *buildings;             /* 0x007999D8, stride 0x108, DWORD +0xC4 */
    const int32_t *map_grid_start;        /* 0x00BCA2D8 */
    const int32_t *view_orientation;      /* 0x00BCA2E0 */
    const int32_t (*image_groups)[2];     /* 0x00F55BB0 */
    const int32_t *ghost_group;           /* 0x005D1184 */
    const int32_t *ghost_offset;          /* 0x005D1188 */
    const int32_t *arrow_image;           /* 0x00F56BE4 */
    const int32_t (*arrow_offsets)[2];    /* 0x005CFCF0, 4 pixel offsets */
    uint16_t *draw_mask;                  /* 0x0070E120 */
    /* 0x0043D300 placement state */
    const int32_t *tile;                  /* 0x00BCA300 */
    const int32_t *tile_x, *tile_y;       /* 0x00BCA304/0x00BCA308 */
    const int32_t *second_landing;        /* 0x00BCA310, non-zero after the first click */
    uint8_t *route_ok;                    /* 0x00BCA314 */
    const int32_t *direction;             /* 0x00BC96E0 */
    const int32_t *range;                 /* 0x00BC96E4 */
    const int32_t *first_building;        /* 0x00BC9800 */
    int32_t *pending_route;               /* 0x0070E13C */
    const int32_t *tile_height;           /* 0x0070E44C */
} PharaohFerryGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x0043D030: scans the widening
   wedge (half-width up to 5) of 2*range+1 rows in `direction` (0, 2, 4 or
   other) from the landing tile (x, y). Other free ferry landings get the red
   ghost; a matching shore with a valid ferry route gets the four arrows at the
   tile's pixel. AL 1 when anything was drawn. */
uint8_t pharaoh_ferry_ghost_scan(const PharaohFerryGhostContext *c,
    const PharaohFerryGhostOperations *o, int32_t direction, int32_t x, int32_t y,
    int32_t pixel_x, int32_t pixel_y, int32_t range);

/* Complete typed C translation of Pharaoh.exe 0x0043D300: the ferry
   landing ghost. First landing: on a free landing the ghost plus scan,
   otherwise on open water a successful scan marks the route; second landing:
   the route to the first building (WORD +6/+8, layout BYTE +3, orientation
   BYTE +0xAA) is validated into a 250-entry path. Failure shows the four
   arrows with mask 0xFFFFF863. */
void pharaoh_ferry_ghost_draw(const PharaohFerryGhostContext *c,
    const PharaohFerryGhostOperations *o);

#endif
