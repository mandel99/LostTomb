#include "ui/LabelText.h"

#include "core/StaticObjects.h"

enum {
    LabelClickCompletedSlot = 6,
    LabelClickCompletedValue = 100,
    LabelClickTransitionValue = 7
};

int32_t LabelAnimationClick(int32_t *animations, int32_t style)
{
    animations[LabelClickCompletedSlot] =
        LabelClickCompletedValue;
    if (animations[style] == LabelClickTransitionValue) {
        (void)NativeReturnZero0047d350();
    }
    return 1;
}

void TextDrawNumberRect(const LabelRenderer *r,
    int32_t value, int32_t prefix, const char *postfix, const int16_t rect[4],
    int32_t font, int32_t color, int32_t dx, int32_t dy)
{
    r->drawNumber(r->userData, value, prefix, postfix,
        rect[0] + r->originX + dx, rect[1] + r->originY + dy, font, color);
}

void TextDrawLanguageRect(const LabelRenderer *r,
    int32_t group, int32_t index, const int16_t rect[4], int32_t font,
    int32_t color, int32_t dx, int32_t dy, int32_t offsetX, int32_t offsetY)
{
    r->drawLanguage(r->userData, group, index,
        rect[0] + r->originX + dx, rect[1] + r->originY + dy,
        font, color, offsetX, offsetY);
}

const PanelOpeningFrame labelOpeningFrames[10] = {
    {0, 14, 10}, {0, 14, 10}, {1, 13, 9}, {1, 13, 9}, {2, 12, 8},
    {3, 11, 7}, {4, 9, 5}, {5, 7, 3}, {6, 5, 1}, {7, 4, 0}
};

enum {
    LabelBlockPixels = 16,
    LargeLabelOpeningValue = 5,
    LargeLabelGrowingValue = 15,
    LargeLabelBlocksOffset = 13,
    LargeLabelOpeningImages = 24,
    LargeLabelOpeningImagesPerStyle = 8,
    LabelPiecesPerStyle = 3,
    SmallLabelFirstValue = 20,
    SmallLabelBlocksOffset = 18,
    SmallLabelImages = 40
};

static int32_t Add(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a - (uint32_t)b); }
static int32_t Mul(int32_t a, uint32_t b)
{ return (int32_t)((uint32_t)a * b); }

static int32_t PiecePart(int32_t index, int32_t blocks)
{
    if (index == 0) return 0;
    return index < blocks - 1 ? 1 : 2;
}

/* Draws the blocks of one strip from the piece images at firstImage. */
static void DrawLabelBlocks(const LabelRenderer *r, int32_t blocks,
    int32_t x, int32_t y, int32_t firstImage)
{
    for (int32_t i = 0; i < blocks; ++i) {
        const int32_t drawX = Add(Mul(i, LabelBlockPixels), x);
        *r->drawY = y;
        *r->drawX = drawX;
        const int32_t image = Add(Add(r->panelButtonImages, firstImage),
            PiecePart(i, blocks));
        *r->currentImage = image;
        r->drawImage(r->userData, image, drawX, y);
    }
}

/* 0x00537000 */
void LabelDrawAnimated(const LabelRenderer *r,
    int32_t id, int32_t x, int32_t y, int32_t widthBlocks,
    int32_t force, int32_t type)
{
    int32_t blocks = widthBlocks;
    if (force != 1) {
        const int32_t animation = r->animations[id];
        if (animation < SmallLabelFirstValue) return;
        blocks = Sub(animation, SmallLabelBlocksOffset);
        if (blocks > widthBlocks) blocks = widthBlocks;
        else x = Add(x, Mul(Sub(widthBlocks, blocks), LabelBlockPixels) / 2);
    }
    DrawLabelBlocks(r, blocks, x, y,
        Add(Mul(type, LabelPiecesPerStyle), SmallLabelImages));
}

/* 0x00536710 */
void LargeLabelDrawAnimated(const LabelRenderer *r,
    int32_t id, int32_t x, int32_t y, int32_t widthBlocks, int32_t type)
{
    const int32_t animation = r->animations[id];
    if (animation < LargeLabelOpeningValue) return;
    if (animation < LargeLabelGrowingValue) {
        const PanelOpeningFrame *const frame =
            &r->openingFrames[animation - LargeLabelOpeningValue];
        const int32_t drawX = Add(Add(
            Mul(Sub(widthBlocks, 2), LabelBlockPixels) / 2, frame->x), x);
        const int32_t drawY = Add(frame->y, y);
        *r->drawX = drawX;
        *r->drawY = drawY;
        const int32_t image = Add(Add(frame->image, Add(
            Mul(type, LargeLabelOpeningImagesPerStyle),
            LargeLabelOpeningImages)), r->panelButtonImages);
        r->drawImage(r->userData, image, drawX, drawY);
        return;
    }
    int32_t blocks = Sub(animation, LargeLabelBlocksOffset);
    if (blocks > widthBlocks) blocks = widthBlocks;
    else x = Add(x, Mul(Sub(widthBlocks, blocks), LabelBlockPixels) / 2);
    DrawLabelBlocks(r, blocks, x, y, Mul(type, LabelPiecesPerStyle));
}
