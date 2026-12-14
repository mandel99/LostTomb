#include "ui/PlacementCost.h"

static int32_t Add(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a - (uint32_t)b); }

void PlacementCostDraw(const PlacementCostContext *c)
{
    if (*c->active == 0 || *c->hidden != 0 || *c->cost == 0) return;
    int32_t x, y;
    CityViewTileToPixel(c->city->state, c->city->projection,
        c->bounds, *c->tileX, *c->tileY, &x, &y);
    const CityViewportGeometry *const viewport = c->city->state->viewport;
    c->clip->clipXMin = viewport->screenX;
    c->clip->clipXMax = viewport->screenRight;
    c->clip->clipYMin = viewport->screenY;
    c->clip->clipYMax = viewport->screenBottom;
    y = Add(y, viewport->tileHalfHeight);
    const int32_t amount = *c->cost;
    const uint32_t affordable = amount <= c->players[*c->currentPlayer].treasury;
    BitmapTextDrawNumberNative(c->font, c->text, c->numberText,
        amount, '@', " ", Add(Add(viewport->tileWidth, 1), x),
        Add(Sub(y, viewport->tileHalfHeight), 1), *c->fontImage, 0);
    const uint16_t color = (uint16_t)(((affordable - 1u) & UINT32_C(0xfffffd3f)) +
        UINT32_C(0xfac1));
    BitmapTextDrawNumberNative(c->font, c->text, c->numberText,
        amount, '@', " ", Add(viewport->tileWidth, x),
        Sub(y, viewport->tileHalfHeight), *c->fontImage, color);
    *c->cost = 0;
    c->clip->clipXMin = 0;
    c->clip->clipXMax = *c->screenWidth;
    c->clip->clipYMin = 0;
    c->clip->clipYMax = *c->screenHeight;
}
