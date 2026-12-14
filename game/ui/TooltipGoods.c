#include "commerce/ResourceIds.h"
#include "ui/TooltipGoods.h"

#include <stdint.h>

enum {
    TooltipMapFlagWalker = 36,
    TooltipSmallHeight = 20,
    TooltipSmallPadding = 5,
    TooltipMouseGap = 20,
    TooltipLowerHalfY = 200,
    TooltipBelow = 10,
    TooltipAbove = 32,
    TooltipLuxuryKindWidth = 60,
    TooltipLuxuryExtraWidth = 50,
    TooltipLuxuryTextGroup = 23,
    TooltipLuxuryTextFirst = 39,
    TooltipWalkerTextGroup = 48,
    TooltipWalkerGrainTextGroup = 49,
    SmallFillRgb565 = 0xbb88,
    SmallFrameRgb565 = 0x58a0,
    SmallTextRgb565 = 0x3922,
    SmallFillRgb555 = 0x5dc8,
    SmallFrameRgb555 = 0x2c40,
    SmallTextRgb555 = 0x1c82
};

static int32_t Add32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static void DrawSmallBox(const TooltipGoodsDrawing *drawing,
    int32_t width)
{
    int32_t fill;
    int32_t frame;

    *drawing->boxWidth = width;
    *drawing->boxHeight = TooltipSmallHeight;
    if (*drawing->mouseX < Add32(width, TooltipMouseGap))
        *drawing->boxX = Add32(*drawing->mouseX, TooltipMouseGap);
    else
        *drawing->boxX = Add32(Add32(*drawing->mouseX, -width),
            -TooltipMouseGap);
    *drawing->boxY = *drawing->mouseY < TooltipLowerHalfY ?
        Add32(*drawing->mouseY, TooltipBelow) :
        Add32(*drawing->mouseY, -TooltipAbove);

    if (*drawing->pixelMode == SpritePixelModeRgb565) {
        *drawing->drawColor = SmallTextRgb565;
        fill = SmallFillRgb565;
        frame = SmallFrameRgb565;
    } else {
        *drawing->drawColor = SmallTextRgb555;
        fill = SmallFillRgb555;
        frame = SmallFrameRgb555;
    }
    GraphicsDrawRect(drawing->graphics, *drawing->boxX,
        *drawing->boxY, width, TooltipSmallHeight, frame);
    GraphicsFillRect(drawing->graphics,
        Add32(*drawing->boxX, 1), Add32(*drawing->boxY, 1),
        Add32(*drawing->boxWidth, -2),
        Add32(*drawing->boxHeight, -2), fill);
}

static int32_t WalkerGoodsText(uint8_t goods, int32_t *group)
{
    *group = TooltipWalkerTextGroup;
    if (goods == Grain) {
        *group = TooltipWalkerGrainTextGroup;
        return 3;
    }
    if (goods == Meat) return 5;
    if (goods == Lettuce) return 6;
    if (goods == Bricks) return 18;
    if (goods == Pottery) return 19;
    if (goods >= Barley && goods <= Limestone) return (int32_t)goods + 9;
    if (goods >= Granite && goods <= Copper) return (int32_t)goods + 13;
    if (goods >= Sandstone && goods <= Lamps) return (int32_t)goods + 26;
    if ((int32_t)goods - 50 < 8) return (int32_t)goods - 40;
    return (int32_t)goods - 10;
}

void TooltipDrawWalkerGoods(
    const WalkerGoodsTooltipContext *context)
{
    const TooltipGoodsDrawing *drawing = context->drawing;
    int32_t walkerId = context->tileWalkerIds[*context->selectedTile];
    const WalkerRecord *walker;
    const uint8_t *text;
    int32_t group;
    int32_t entry;
    int32_t width;
    uint16_t savedColor;

    if (walkerId == 0)
        return;
    walker = &context->walkers[walkerId];
    while (walker->type != TooltipMapFlagWalker) {
        walkerId = walker->nextWalkerIdOnSameTile;
        if (walkerId == 0)
            return;
        walker = &context->walkers[walkerId];
    }

    entry = WalkerGoodsText(walker->resourceId, &group);
    TextSelect(drawing->textSelection, group, entry);
    text = (const uint8_t *)drawing->textSelection->current;
    width = Add32(BitmapTextWidthNative(drawing->font, text,
        drawing->glyphMap, drawing->currentGlyph), TooltipMouseGap);
    savedColor = *drawing->drawColor;
    DrawSmallBox(drawing, width);
    *drawing->textState->cursorX = 0;
    BitmapTextDrawNative(drawing->font, drawing->textState, text,
        Add32(*drawing->boxX, TooltipSmallPadding),
        Add32(*drawing->boxY, TooltipSmallPadding),
        *drawing->fontId, *drawing->drawColor);
    *drawing->drawColor = savedColor;
}

void TooltipDrawLuxuryGoods(
    const LuxuryGoodsTooltipContext *context)
{
    const TooltipGoodsDrawing *drawing = context->drawing;
    int32_t kinds[LuxuryKindCount] = {0};
    const int32_t count = EmpireCountLuxuryGoodsKinds(
        context->luxuryGoods, kinds);
    const int32_t width = Add32(count * TooltipLuxuryKindWidth,
        TooltipLuxuryExtraWidth);
    uint16_t savedColor = *drawing->drawColor;
    int32_t drawn = 0;
    int32_t kind;

    DrawSmallBox(drawing, width);
    *drawing->textState->cursorX = 0;
    for (kind = 0; kind < LuxuryKindCount; ++kind) {
        int32_t x;
        int32_t y;
        if (kinds[kind] == 0)
            continue;
        x = Add32(Add32(*drawing->textState->cursorX,
            *drawing->boxX), TooltipSmallPadding);
        y = Add32(*drawing->boxY, TooltipSmallPadding);
        if (drawn != 0) {
            BitmapTextDrawNative(drawing->font,
                drawing->textState, context->commaText, x, y,
                *drawing->fontId, *drawing->drawColor);
            x = Add32(Add32(*drawing->textState->cursorX,
                *drawing->boxX), TooltipSmallPadding);
        }
        BitmapTextDrawSelectionNative(drawing->font,
            drawing->textState, drawing->textSelection,
            TooltipLuxuryTextGroup, kind + TooltipLuxuryTextFirst,
            x, y, *drawing->fontId, *drawing->drawColor);
        ++drawn;
    }
    *drawing->drawColor = savedColor;
}
