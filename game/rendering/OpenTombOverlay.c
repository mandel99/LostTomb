#include "map/TerrainFlags.h"
#include "rendering/OpenTombOverlay.h"

static int32_t WrapAdd(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t WrapSubtract(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

/* Complete typed C translation of Pharaoh.exe 0x00432820. */
void MapDrawOpenTombOverlayTop(
    const OpenTombOverlayContext *context, int32_t x, int32_t y)
{
    int32_t image;
    const int32_t tile = *context->currentTile;

    if ((context->terrain[tile] & TerrainMaskMonumentRock) ==
        UINT32_C(0x20000002)) {
        image = *context->waterTileImage;
        *context->activeImage = image;
        (void)ImageDrawIsometricTop(
            context->upperSprite, image, x, y);
        return;
    }

    image = context->imageIds[tile];
    *context->activeImage = image;
    switch (context->footprintSizes[tile] & 0x0fu) {
    case 1:
        x = WrapAdd(x, WrapAdd(*context->tileWidth, 1));
        y = WrapSubtract(y, *context->tileHeight);
        break;
    case 2:
        x = WrapAdd(x, WrapAdd(*context->size2X, 2));
        y = WrapSubtract(y, *context->size2Y);
        break;
    case 3:
        x = WrapAdd(x, WrapAdd(*context->size3X, 3));
        y = WrapSubtract(y, *context->size3Y);
        break;
    case 4:
        x = WrapAdd(x, WrapAdd(*context->size4X, 4));
        y = WrapSubtract(y, *context->size4Y);
        break;
    case 5:
        x = WrapAdd(x, WrapAdd(
            WrapAdd(*context->size4X, *context->tileWidth), 5));
        y = WrapSubtract(
            WrapSubtract(y, *context->size4Y), *context->tileHeight);
        break;
    default:
        break;
    }
    (void)ImageDrawIsometricTop(
        context->upperSprite, image, x, y);
}
