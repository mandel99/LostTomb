#ifndef PHARAOH_MAP_VENUE_TILES_H
#define PHARAOH_MAP_VENUE_TILES_H

#include <stdint.h>

typedef struct PharaohVenueTileContext {
    uint32_t *images;               /* 0x00B7482C */
    uint32_t *terrain;              /* 0x00AF598C */
    uint16_t *building_ids;         /* 0x00B4E6FC */
    uint8_t *building_footprints;   /* 0x00B285CC */
    const uint8_t *random;          /* 0x00ACF85C */
    uint8_t *citizen_routing;       /* 0x00EE0C50 */
    uint8_t *edges;                 /* 0x00B67D1C */
    uint32_t orientation;
    uint32_t skip_image_a;
    uint32_t plaza_image_base;
    uint32_t skip_image_b;
    uint32_t random_plaza_base;
    uint32_t default_venue_image;
    uint32_t venue_image_base_2x2;  /* venue tiles by footprint size */
    uint32_t venue_image_base_3x3;
    uint32_t venue_image_base_4x4;
    uint32_t venue_image_base_5x5;
    const int32_t *venue_offsets;   /* 0x005D2078: 4 turns per venue */
} PharaohVenueTileContext;

struct PharaohMapSurfaceContext;
/* The caller supplies citizen_routing (the live citizen-routing byte grid). */
void pharaoh_map_bind_venue_tiles(PharaohVenueTileContext *context,
    const struct PharaohMapSurfaceContext *surface);

void pharaoh_map_add_venue_plaza_tiles(PharaohVenueTileContext *context,
    uint32_t grid_offset, int32_t building_type, uint16_t building_id);

#endif
