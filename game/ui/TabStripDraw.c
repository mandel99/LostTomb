/* Tab strip borders and stacked sprite column. */
#include "ui/TabStripDraw.h"

void TabStripDrawTab(const TabStripContext *c, int32_t tab)
{
    InfoLayoutDrawBorder(c->layout, 0, *c->panelX + tab * 120 - 40,
        *c->panelY + 0x11e, 0x78, 0x42, *c->selectedTab == tab, *c->originX, *c->originY);
}

void TabStripDrawAll(const TabStripContext *c)
{
    const int32_t gap = 5 - *c->tabCountGap;
    if (gap >= 5 || gap > 0) return;
    for (int32_t tab = 1, offset = 0x78; offset < 0x1e1; ++tab, offset += 0x78)
        InfoLayoutDrawBorder(c->layout, 0, offset - 40 + *c->panelX,
            *c->panelY + 0x11e, 0x78, 0x42, *c->selectedTab == tab, *c->originX, *c->originY);
}

static int32_t ImageHeight(const ImageDrawContext *d, int32_t image)
{
    if (image >= *d->imageCount) image = 0;
    return d->images[image].height;
}

void SpriteColumnDraw(const SpriteColumnContext *c, int32_t x, int32_t y,
    int32_t length, int32_t cap)
{
    int32_t row = y - ImageHeight(c->drawing, *c->baseImage);
    int32_t middle;
    (void)ImageDraw(c->drawing, *c->baseImage, x, row);
    middle = *c->baseImage + 1;
    for (int32_t n = length / 2 + length; n > 0; --n)
        (void)ImageDraw(c->drawing, middle, x + 15, --row);
    if (cap != 0) {
        const int32_t top = *c->baseImage + 2;
        (void)ImageDraw(c->drawing, top, x - 2, row - ImageHeight(c->drawing, top));
    }
}
