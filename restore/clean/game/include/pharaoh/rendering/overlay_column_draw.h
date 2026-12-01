#ifndef PHARAOH_RENDERING_OVERLAY_COLUMN_DRAW_H
#define PHARAOH_RENDERING_OVERLAY_COLUMN_DRAW_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/rendering/image_draw.h"

typedef struct PharaohOverlayColumnDrawContext {
    PharaohImageDrawContext *images;      /* 0x0053E590, receiver 0x00F55BB0 */
    const int32_t *column_image_base;     /* 0x00F56754 */
    const int32_t *image_count;           /* 0x0126517C */
    const uint8_t *image_records;         /* 0x010D6A00, 0x40 bytes, WORD height +0x0E */
    int32_t *active_image;                /* 0x00D3B5C0 */
    const PharaohBuildingTypeRecord *buildings;
} PharaohOverlayColumnDrawContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_overlay_column_draw(const PharaohOverlayColumnDrawContext *c, int32_t height,
    int32_t x, int32_t y, int32_t style);                                /* 0x004361A0 */
void pharaoh_overlay_column_draw_outlined(const PharaohOverlayColumnDrawContext *c,
    int32_t height, int32_t x, int32_t y, int32_t style);                /* 0x00436180 */
void pharaoh_overlay_coverage_column_draw(const PharaohOverlayColumnDrawContext *c,
    int32_t building_id, int32_t x, int32_t y);                          /* 0x00436140 */

#endif
