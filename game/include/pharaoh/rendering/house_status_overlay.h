#ifndef PHARAOH_RENDERING_HOUSE_STATUS_OVERLAY_H
#define PHARAOH_RENDERING_HOUSE_STATUS_OVERLAY_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/rendering/image_draw.h"

typedef struct PharaohHouseStatusOverlayContext {
    const PharaohBuildingTypeRecord *buildings;
    PharaohImageDrawContext *images;           /* 0x0053E590, receiver 0x00F55BB0 */
    const uint32_t *tile_images;               /* 0x00B7482C */
    const int32_t *current_cell;               /* 0x0070E488 */
    int32_t *active_image;                     /* 0x00D3B5C0 */
    const int32_t *tile_width;                 /* 0x0070E45C */
    const int32_t *sickness_image, *frog_image; /* 0x00F56724/0x00F572E4 */
} PharaohHouseStatusOverlayContext;

/* Complete typed C translation of Pharaoh.exe 0x004360A0: houses (BYTE +5)
   with status BYTE +0x87 1 (sick) or 2 (frogs) get their marker. */
void pharaoh_house_status_overlay_draw(const PharaohHouseStatusOverlayContext *c,
    int32_t building_id, int32_t x, int32_t y);

#endif
