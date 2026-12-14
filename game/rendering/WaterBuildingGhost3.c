/* Size-3 water building construction preview. */
#include "rendering/WaterBuildingGhost3.h"

void WaterBuildingGhost3Draw(const WaterGhost3State *s, int32_t imageGroup)
{
    const EditorToolGhostContext *c = s->tool;
    int32_t px, py, result;

    CityViewTileToPixel(c->view->state, c->view->projection, c->view->mapBounds,
        *c->cursorX, *c->cursorY, &px, &py);
    py += *c->tileHeight;
    result = s->orientation(s->userData, *c->cursorX, *c->cursorY, 1);
    if (*s->treasury < -4999) {
        result = 999;
    } else if (result == 0) {
        const int32_t v = *s->variant;
        const int32_t image = c->imageGroups[imageGroup].firstImage +
            (v == 0 ? 0 : v == 1 ? 1 : v == 2 ? 2 : 3);
        const int32_t y = py - *c->tileHeight;
        UpperSpriteDrawContext top = *c->upper;
        *c->tint = 0x1fe3;
        (void)ImageDraw(c->images, image, px, y);
        top.tintMask = *c->tint;
        (void)ImageDrawIsometricTop(&top, image, px, y);
        *c->tint = 0;
        return;
    }
    for (int32_t i = 0; i < 9; ++i) {
        (void)ImageDrawMasked(c->images, *c->blockedImage, c->tileOffsets[i][0] + px,
            (c->tileOffsets[i][1] - *c->tileHeight) + py,
            result == 0 ? 0x1fe3u : 0xfffff863u);
    }
}
