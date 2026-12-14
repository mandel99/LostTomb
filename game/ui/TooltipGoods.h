#pragma once

#include "commerce/LuxuryGoods.h"
#include "assets/SpritePixelConversion.h"
#include "rendering/Primitives.h"
#include "runtime/TextLoading.h"
#include "ui/BitmapFont.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include <stdint.h>

typedef struct TooltipGoodsDrawing {
    GraphicsPrimitives *graphics;
    const BitmapFont *font;
    BitmapTextDrawState *textState;
    TextSelection *textSelection;
    const uint8_t *glyphMap;
    uint32_t *currentGlyph;
    const int32_t *fontId;      /* 0x00F56F84 */
    const int32_t *pixelMode; /* 0x00E92DFC */
    const int32_t *mouseX;      /* 0x00E38E34 */
    const int32_t *mouseY;      /* 0x00E38E30 */
    int32_t *boxX;              /* 0x00D3A6D8 */
    int32_t *boxY;              /* 0x00D3A6D4 */
    int32_t *boxWidth;          /* 0x00D3A6D0 */
    int32_t *boxHeight;         /* 0x00D3A6CC */
    uint16_t *drawColor;        /* 0x00D3B51C */
} TooltipGoodsDrawing;

typedef struct WalkerGoodsTooltipContext {
    const TooltipGoodsDrawing *drawing;
    const int16_t *tileWalkerIds;          /* 0x00B350DC */
    const int32_t *selectedTile;            /* 0x00BCA2C4 */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} WalkerGoodsTooltipContext;

typedef struct LuxuryGoodsTooltipContext {
    const TooltipGoodsDrawing *drawing;
    const LuxuryGoodsContext *luxuryGoods;
    const uint8_t *commaText; /* 0x005E0400 */
} LuxuryGoodsTooltipContext;

/* Complete typed translations of native 0x004CA9A0 and 0x004CB300. */
void TooltipDrawWalkerGoods(
    const WalkerGoodsTooltipContext *context);
void TooltipDrawLuxuryGoods(
    const LuxuryGoodsTooltipContext *context);
