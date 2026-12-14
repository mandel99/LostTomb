/* Sickness and frog markers over houses. */
#include "rendering/HouseStatusOverlay.h"

void HouseStatusOverlayDraw(const HouseStatusOverlayContext *c,
    int32_t buildingId, int32_t x, int32_t y)
{
    const BuildingTypeRecord *b = &c->buildings[buildingId];
    const uint8_t status = ((const uint8_t *)b)[0x87];
    const int32_t markerX = (b->size - 1) * *c->tileWidth + 0x12 + x;

    *c->activeImage = (int32_t)c->tileImages[*c->currentCell];
    if (b->houseSize == 0) {
        return;
    }
    if (status == 1) {
        (void)ImageDraw(c->images, *c->sicknessImage, markerX, y);
    } else if (status == 2) {
        (void)ImageDraw(c->images, *c->frogImage, markerX, y);
    }
}
