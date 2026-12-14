#include "ui/ButtonBorder.h"

static int32_t Add(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a - (uint32_t)b); }
static int32_t Times16(int32_t value)
{ return (int32_t)((uint32_t)value * 16u); }

void ButtonBorderDraw(const ButtonBorderContext *context,
    int32_t style, int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t flags)
{
    const int32_t columns = width / 16 + (width % 16 != 0);
    const int32_t rows = height / 16 + (height % 16 != 0);
    const int32_t rightTrim = Sub(Times16(columns), width);
    const int32_t bottomTrim = Sub(Times16(rows), height);
    const int32_t base = Add(*context->imageBase, flags != 0 ? 8 : 0);
    (void)style;
    for (int32_t row = 0; row < rows; ++row) {
        const int32_t rowY = Add(Times16(row), y);
        for (int32_t column = 0; column < columns; ++column) {
            *context->tileX00d3b5e0 = Add(Times16(column), x);
            *context->tileY00d3b5dc = rowY;
            int32_t drawX = *context->tileX00d3b5e0;
            int32_t drawY = rowY;
            int32_t image;
            if (row == 0) {
                if (column == 0) image = base;
                else if (column < columns - 1) image = Add(base, 1);
                else { image = Add(base, 2); drawX = Sub(drawX, rightTrim); }
            } else if (row >= rows - 1) {
                drawY = Sub(drawY, bottomTrim);
                if (column == 0) image = Add(base, 6);
                else if (column < columns - 1) image = Add(base, 5);
                else { image = Add(base, 4); drawX = Sub(drawX, rightTrim); }
            } else if (column == 0) {
                image = Add(base, 7);
            } else if (column >= columns - 1) {
                image = Add(base, 3);
                drawX = Sub(drawX, rightTrim);
            } else {
                continue;
            }
            (void)ImageDraw(context->drawing, image, drawX, drawY);
        }
    }
}

void UiLayoutClearHighlight(const PanelFrameNativeContext *panel)
{ PanelFrameDrawNative(panel, 0, 0, 6, 6); }

static void Clear(void *data)
{
    LayoutHighlightDrawing *const drawing = data;
    UiLayoutClearHighlight(&drawing->panel);
}
static void Border(void *data, int32_t style, int32_t x, int32_t y,
    int32_t width, int32_t height, uint32_t flags)
{
    LayoutHighlightDrawing *const drawing = data;
    ButtonBorderDraw(&drawing->border,
        style, x, y, width, height, flags);
}

void UiLayoutBindHighlight(LayoutHighlightState *state,
    LayoutHighlightDrawing *drawing, ImageDrawContext *images,
    const int32_t *panelImageBase, const int32_t *borderImageBase,
    uint32_t *currentImage, int32_t *tileX, int32_t *tileY)
{
    drawing->panel = (PanelFrameNativeContext){images, panelImageBase,
        currentImage, tileX, tileY};
    drawing->border = (ButtonBorderContext){images, borderImageBase,
        tileX, tileY};
    state->userData = drawing;
    state->clearHighlight = Clear;
    state->drawBorder = Border;
}
