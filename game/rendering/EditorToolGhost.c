/* Map editor tool cursor preview. */
#include "rendering/EditorToolGhost.h"

#include "core/StaticObjects.h"

_Static_assert(sizeof(EditorToolImage) == 0x14, "native editor tool stride");

void EditorToolGhostDraw(const EditorToolGhostContext *c)
{
    const EditorToolImage *t = &c->tools[*c->tool];
    int32_t px, py;

    CityViewTileToPixel(c->view->state, c->view->projection, c->view->mapBounds,
        *c->cursorX, *c->cursorY, &px, &py);
    py += *c->tileHeight;
    if (NativeReturnZero0047d350() == 0) {
        const int32_t image = c->imageGroups[t->imageGroup].firstImage + t->imageOffset +
            *c->variant;
        UpperSpriteDrawContext top = *c->upper;
        const int32_t y = py - *c->tileHeight;
        *c->tint = 0x1fe3;
        (void)ImageDraw(c->images, image, px, y);
        top.tintMask = *c->tint;
        (void)ImageDrawIsometricTop(&top, image, px, y);
        *c->tint = 0;
        return;
    }
    for (int32_t i = 0; i < 4; ++i) {
        (void)ImageDrawMasked(c->images, *c->blockedImage, c->tileOffsets[i][0] + px,
            (c->tileOffsets[i][1] - *c->tileHeight) + py, 0xfffff863u);
    }
}
