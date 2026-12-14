/* Overlay column sprites: base, top and stacked middle pieces. */
#include "rendering/OverlayColumnDraw.h"

#include <string.h>

#include "core/PercentageScale.h"
#include "assets/SpriteLibraries.h"
#include <stddef.h>

/* The native addresses the sprite image records (0x010D69F8) through the
   +8 cell of record 0: 0x010D6A0C/0x010D6A0E are the width and height. */
static const SpriteImageRecordContext *ImageRecord(const uint8_t *imageRecords, int32_t record)
{
    return (const SpriteImageRecordContext *)(const void *)
        (imageRecords - offsetof(SpriteImageRecordContext, isometricTopBytes)) + record;
}

static void Draw(const OverlayColumnDrawContext *c, int32_t image, int32_t x, int32_t y)
{
    (void)ImageDraw(c->images, image, x, y);
}

/* 0x004361A0: height is capped at 10; style 2 uses colour offset 12, other
   non-zero styles 9/6/3/0 by height (>= 9, 7, 5). */
void OverlayColumnDraw(const OverlayColumnDrawContext *c, int32_t height,
    int32_t x, int32_t y, int32_t style)
{
    const int32_t h = height > 10 ? 10 : height;
    int32_t offset = 0, image, record;
    int16_t topHeight;

    if (style == 2) {
        offset = 0x0c;
    } else if (style != 0) {
        offset = h >= 9 ? 9 : h >= 7 ? 6 : h >= 5 ? 3 : 0;
    }
    image = *c->columnImageBase + offset;
    record = image < *c->imageCount ? image : 0;
    topHeight = ImageRecord(c->imageRecords, record)->height;
    if (h == 0) {
        *c->activeImage = image + 2;
        Draw(c, image + 2, x + 9, y - 8);
        return;
    }
    if (h == 1) {
        Draw(c, image + 2, x + 9, y - 8);
        Draw(c, image, x + 5, y - topHeight + 5);
        return;
    }
    Draw(c, image + 2, x + 9, y - 8);
    Draw(c, image, x + 5, y - h * 10 - topHeight + 0x0f);
    *c->activeImage = *c->columnImageBase + offset + 1;
    for (int32_t i = h - 1, py = y - 5; i > 0; --i, py -= 10) {
        Draw(c, *c->activeImage, x + 0x11, py);
    }
}

/* 0x00436180 */
void OverlayColumnDrawOutlined(const OverlayColumnDrawContext *c,
    int32_t height, int32_t x, int32_t y, int32_t style)
{
    OverlayColumnDraw(c, height, x, y, style);
}

/* 0x00436140: non-house buildings show houses covered out of 300. */
void OverlayCoverageColumnDraw(const OverlayColumnDrawContext *c,
    int32_t buildingId, int32_t x, int32_t y)
{
    const BuildingTypeRecord *b = &c->buildings[buildingId];

    if (b->houseSize == 0) {
        OverlayColumnDraw(c, ScaleValueToPercent(b->housesCovered, 300).value,
            x, y, 0);
    }
}
