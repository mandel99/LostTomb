#include "ui/TooltipTextPanels.h"

#include <stdint.h>
#include <string.h>
#include "scenario/PlayerRecord.h"
#include <stddef.h>

enum {
    TooltipTextWidth = 220,
    TooltipTextInnerWidth = 190,
    TooltipTextWideWidth = 300,
    TooltipTextWideInnerWidth = 270,
    TooltipTextInset = 30,
    TooltipBorder = 20,
    TooltipPadding = 5,
    TooltipTextTop = 7,
    TooltipLineHeight = 16,
    TooltipExtraHeight = 10,
    TooltipViewportLines = 30,
    TooltipNarrowMaxLines = 2,
    TooltipMouseGap = 20,
    TooltipBelow = 50,
    TooltipAbove = 72,
    TooltipLowerHalfY = 200,
    TooltipMeasureColor = 0x4208,
    TooltipSenateWidth = 180,
    TooltipSenateHeight = 120,
    TooltipSenateRightEdge = 200,
    TooltipSenateBelow = 10,
    TooltipSenateAbove = 32,
    TooltipSenateRows = 6,
    TooltipSenateRowHeight = 14,
    TooltipSenateValueX = 140,
    TooltipSenateTextGroup = 68,
    TooltipNumberPrefixNone = 0x40,
    TooltipFillRgb565 = 0xbb88,
    TooltipFrameRgb565 = 0x58a0,
    TooltipShadowRgb565 = 0x3922,
    TooltipTextRgb565 = 0xff3a,
    TooltipFillRgb555 = 0x5dc8,
    TooltipFrameRgb555 = 0x2c40,
    TooltipShadowRgb555 = 0x1c82,
    TooltipTextRgb555 = 0x7f9a
};

static int32_t Add32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static void BoxColors(const TooltipGoodsDrawing *drawing,
    int32_t *frame, int32_t *fill)
{
    if (*drawing->pixelMode == SpritePixelModeRgb565) {
        *frame = TooltipFrameRgb565;
        *fill = TooltipFillRgb565;
    } else {
        *frame = TooltipFrameRgb555;
        *fill = TooltipFillRgb555;
    }
}

static void DrawBox(const TooltipGoodsDrawing *drawing,
    int32_t width, int32_t height)
{
    int32_t frame;
    int32_t fill;
    BoxColors(drawing, &frame, &fill);
    GraphicsDrawRect(drawing->graphics, *drawing->boxX,
        *drawing->boxY, width, height, frame);
    GraphicsFillRect(drawing->graphics,
        Add32(*drawing->boxX, 1), Add32(*drawing->boxY, 1),
        Add32(width, -2), Add32(height, -2), fill);
}

static void MeasureComposed(const ComposedTooltipContext *context,
    int32_t width)
{
    RichTextState *rich = context->richText;
    rich->scrollPosition = 0;
    rich->viewportLines = TooltipViewportLines;
    RichTextDraw(rich, context->richTextOperations,
        context->text, Add32(*context->drawing->boxX, TooltipPadding),
        Add32(*context->drawing->boxY, TooltipPadding), width, 1, 0);
    *context->drawing->boxHeight =
        Add32(rich->lineCount * TooltipLineHeight, TooltipExtraHeight);
}

void TooltipDrawComposedTextBox(
    const ComposedTooltipContext *context)
{
    const TooltipGoodsDrawing *drawing = context->drawing;
    RichTextState *rich = context->richText;

    rich->normalFont = (uint32_t)*drawing->fontId;
    rich->linkFont = (uint32_t)*drawing->fontId;
    *drawing->boxWidth = TooltipTextWidth;
    *drawing->drawColor = TooltipMeasureColor;
    rich->color = TooltipMeasureColor;
    MeasureComposed(context, TooltipTextInnerWidth);
    if (rich->lineCount > TooltipNarrowMaxLines) {
        *drawing->boxWidth = TooltipTextWideWidth;
        MeasureComposed(context, TooltipTextWideInnerWidth);
    }

    if (*drawing->mouseX < Add32(*drawing->boxWidth, TooltipBorder))
        *drawing->boxX = Add32(*drawing->mouseX, TooltipMouseGap);
    else
        *drawing->boxX = Add32(Add32(*drawing->mouseX,
            -*drawing->boxWidth), -TooltipMouseGap);
    *drawing->boxY = Add32(*drawing->mouseY, TooltipBelow);
    if (*drawing->mouseY >= TooltipLowerHalfY)
        *drawing->boxY = Add32(*drawing->mouseY, -TooltipAbove);

    DrawBox(drawing, Add32(*drawing->boxWidth, TooltipBorder),
        *drawing->boxHeight);
    RichTextDraw(rich, context->richTextOperations,
        context->text, Add32(*drawing->boxX, TooltipPadding),
        Add32(*drawing->boxY, TooltipTextTop),
        Add32(*drawing->boxWidth, -TooltipTextInset), 0, 0);
}

void TooltipDrawSenate(
    const SenateTooltipContext *context)
{
    static const int32_t labels[TooltipSenateRows] = {
        135, 136, 137, 138, 139, 142
    };
    const TooltipGoodsDrawing *drawing = context->drawing;
    static const uint32_t valueOffsets[TooltipSenateRows] = {
        offsetof(ScenarioPlayerRuntime, unemploymentRate),
        offsetof(ScenarioPlayerRuntime, cultureRating),
        offsetof(ScenarioPlayerRuntime, prosperityRating),
        offsetof(ScenarioPlayerRuntime, monumentRating),
        offsetof(ScenarioPlayerRuntime, kingdomRating),
        offsetof(ScenarioPlayerRuntime, taxRate)
    };
    const uint8_t *const record = context->cityRecords +
        (size_t)(uint32_t)*context->playerIndex * sizeof(ScenarioPlayerRuntime);
    int32_t rowValues[TooltipSenateRows];
    const char *suffixes[TooltipSenateRows] = {
        context->percentSuffix, context->emptySuffix,
        context->emptySuffix, context->emptySuffix,
        context->emptySuffix, context->percentSuffix
    };
    const int32_t shadow = *drawing->pixelMode == SpritePixelModeRgb565 ?
        TooltipShadowRgb565 : TooltipShadowRgb555;
    const int32_t color = *drawing->pixelMode == SpritePixelModeRgb565 ?
        TooltipTextRgb565 : TooltipTextRgb555;
    int32_t row;
    int32_t y = 0;

    for (row = 0; row < TooltipSenateRows; ++row)
        memcpy(&rowValues[row], record + valueOffsets[row], 4);
    *drawing->boxWidth = TooltipSenateWidth;
    *drawing->boxHeight = TooltipSenateHeight;
    *drawing->boxX = *drawing->mouseX < TooltipSenateRightEdge ?
        Add32(*drawing->mouseX, TooltipMouseGap) :
        Add32(*drawing->mouseX, -TooltipSenateRightEdge);
    *drawing->boxY = Add32(*drawing->mouseY, TooltipSenateBelow);
    if (*drawing->mouseY >= TooltipLowerHalfY)
        *drawing->boxY = Add32(*drawing->mouseY, -TooltipSenateAbove);
    DrawBox(drawing, TooltipSenateWidth, TooltipSenateHeight);

    for (row = 0; row < TooltipSenateRows;
         ++row, y = Add32(y, TooltipSenateRowHeight)) {
        const int32_t textX = Add32(*drawing->boxX, TooltipPadding);
        const int32_t valueX = Add32(*drawing->boxX,
            TooltipSenateValueX);
        const int32_t rowY = Add32(Add32(y, TooltipPadding),
            *drawing->boxY);
        BitmapTextDrawSelectionNative(drawing->font,
            drawing->textState, drawing->textSelection,
            TooltipSenateTextGroup, labels[row], textX, rowY,
            *drawing->fontId, (uint16_t)shadow);
        BitmapTextDrawSelectionNative(drawing->font,
            drawing->textState, drawing->textSelection,
            TooltipSenateTextGroup, labels[row], Add32(textX, -1),
            Add32(rowY, -1), *drawing->fontId, (uint16_t)color);
        BitmapTextDrawNumberNative(drawing->font,
            drawing->textState, context->numberScratch, rowValues[row],
            TooltipNumberPrefixNone, suffixes[row], valueX, rowY,
            *drawing->fontId, (uint16_t)shadow);
        BitmapTextDrawNumberNative(drawing->font,
            drawing->textState, context->numberScratch, rowValues[row],
            TooltipNumberPrefixNone, suffixes[row], Add32(valueX, -1),
            Add32(rowY, -1), *drawing->fontId, (uint16_t)color);
    }
}
