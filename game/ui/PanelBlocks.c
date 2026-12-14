#include "ui/PanelBlocks.h"

static int32_t Add(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a - (uint32_t)b); }
static int32_t Mul(int32_t a, uint32_t b)
{ return (int32_t)((uint32_t)a * b); }
static int32_t Part(int32_t index, int32_t count)
{ return index == 0 ? 0 : index < count - 1 ? 1 : 2; }

void PanelBlocksDraw(const PanelBlocksContext *c, int32_t kind,
    int32_t x, int32_t y, int32_t width, int32_t height, int32_t style)
{
    const int32_t value = c->animations[kind];
    if (value <= 4) return;
    if (value < 15) {
        const PanelOpeningFrame *const frame = &c->openingFrames[value - 5];
        *c->drawX = Add(Add(Mul(Sub(width, 2), 16u) / 2, frame->x), x);
        *c->drawY = Add(Add(Mul(Sub(height, 2), 16u) / 2, frame->y), y);
        const int32_t image = Add(Add(Add(frame->image, 24), Mul(style, 8u)),
            *c->imageBase);
        (void)ImageDraw(c->drawing, image, *c->drawX, *c->drawY);
        return;
    }
    const int32_t blocks = Sub(value, 13);
    int32_t columns;
    if (width < blocks) columns = width;
    else { x = Add(x, Mul(Sub(width, blocks), 16u) / 2); columns = blocks; }
    if (blocks <= height) { y = Add(y, Mul(Sub(height, blocks), 16u) / 2); height = blocks; }
    for (int32_t row = 0; row < height; ++row) {
        const int32_t rowY = Add(Mul(row, 16u), y);
        for (int32_t column = 0; column < columns; ++column) {
            *c->drawX = Add(Mul(column, 16u), x);
            const int32_t offset = Add(Add(Mul(style, 9u), 6),
                Add(Mul(Part(row, height), 3u), Part(column, columns)));
            *c->drawY = rowY;
            *c->currentImage = (uint32_t)Add(*c->imageBase, offset);
            if (kind == 8)
                (void)ImageDrawMasked(c->drawing,
                    (int32_t)*c->currentImage, *c->drawX, rowY, UINT32_C(0xfffff863));
            else (void)ImageDraw(c->drawing,
                (int32_t)*c->currentImage, *c->drawX, rowY);
        }
    }
}
