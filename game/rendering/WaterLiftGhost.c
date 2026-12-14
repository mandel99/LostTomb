/* Water building construction preview. */
#include "map/TerrainFlags.h"
#include "rendering/WaterLiftGhost.h"

void WaterLiftGhostDraw(const WaterLiftGhostState *s,
    const WaterLiftGhostOperations *o, int32_t unused, int32_t mode)
{
    const EditorToolGhostContext *c = s->tool;
    const BuildingTypeProperties *t = &c->tools[*c->tool];
    int32_t px, py, image, result;
    uint32_t mask;

    (void)unused;
    CityViewTileToPixel(c->view->state, c->view->projection, c->view->mapBounds,
        *c->cursorX, *c->cursorY, &px, &py);
    py += *c->tileHeight;
    image = c->imageGroups[t->imageGroup].firstImage + t->imageOffset;
    result = o->orientation(o->userData, *c->cursorX, *c->cursorY, 1, mode);
    if (*s->treasury < -4999) {
        result = 999;
    } else if (result == 0) {
        UpperSpriteDrawContext top = *c->upper;
        const int32_t y = py - *c->tileHeight;
        if (image < *s->liftImageBase || image > *s->liftImageBase + 0x0b) {
            image += *s->liftVariant;
        } else {
            *s->regionBlocked = o->regionBlocked(o->userData, *c->cursorX, *c->cursorY, 2, 2,
                TerrainFlagFloodplain);
            image = o->liftImage(o->userData, *s->liftVariant, 0);
        }
        *c->tint = 0x1fe3;
        (void)ImageDraw(c->images, image, px, y);
        top.tintMask = *c->tint;
        (void)ImageDrawIsometricTop(&top, image, px, y);
        *c->tint = 0;
        return;
    }
    mask = result == 0 ? 0x1fe3u : 0xfffff863u;
    for (int32_t i = 0; i < 4; ++i) {
        (void)ImageDrawMasked(c->images, *c->blockedImage, c->tileOffsets[i][0] + px,
            (c->tileOffsets[i][1] - *c->tileHeight) + py, mask);
    }
}
