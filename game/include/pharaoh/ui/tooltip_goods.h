#ifndef PHARAOH_UI_TOOLTIP_GOODS_H
#define PHARAOH_UI_TOOLTIP_GOODS_H

#include "pharaoh/commerce/luxury_goods.h"
#include "pharaoh/assets/sprite_pixel_conversion.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/bitmap_font.h"
#include "pharaoh/walker/record_queries.h"

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohTooltipGoodsDrawing {
    PharaohGraphicsPrimitives *graphics;
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *text_state;
    PharaohTextSelection *text_selection;
    const uint8_t *glyph_map;
    uint32_t *current_glyph;
    const int32_t *font_id;      /* 0x00F56F84 */
    const int32_t *pixel_mode; /* 0x00E92DFC */
    const int32_t *mouse_x;      /* 0x00E38E34 */
    const int32_t *mouse_y;      /* 0x00E38E30 */
    int32_t *box_x;              /* 0x00D3A6D8 */
    int32_t *box_y;              /* 0x00D3A6D4 */
    int32_t *box_width;          /* 0x00D3A6D0 */
    int32_t *box_height;         /* 0x00D3A6CC */
    uint16_t *draw_color;        /* 0x00D3B51C */
} PharaohTooltipGoodsDrawing;

typedef struct PharaohWalkerGoodsTooltipContext {
    const PharaohTooltipGoodsDrawing *drawing;
    const int16_t *tile_walker_ids;          /* 0x00B350DC */
    const int32_t *selected_tile;            /* 0x00BCA2C4 */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohWalkerGoodsTooltipContext;

typedef struct PharaohLuxuryGoodsTooltipContext {
    const PharaohTooltipGoodsDrawing *drawing;
    const PharaohLuxuryGoodsContext *luxury_goods;
    const uint8_t *comma_text; /* 0x005E0400 */
} PharaohLuxuryGoodsTooltipContext;

/* Complete typed translations of native 0x004CA9A0 and 0x004CB300. */
void pharaoh_tooltip_draw_walker_goods(
    const PharaohWalkerGoodsTooltipContext *context);
void pharaoh_tooltip_draw_luxury_goods(
    const PharaohLuxuryGoodsTooltipContext *context);

#endif
