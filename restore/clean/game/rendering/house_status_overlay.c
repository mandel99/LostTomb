/* Sickness and frog markers over houses. */
#include "pharaoh/rendering/house_status_overlay.h"

void pharaoh_house_status_overlay_draw(const PharaohHouseStatusOverlayContext *c,
    int32_t building_id, int32_t x, int32_t y)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    const uint8_t status = ((const uint8_t *)b)[0x87];
    const int32_t marker_x = (b->size - 1) * *c->tile_width + 0x12 + x;

    *c->active_image = (int32_t)c->tile_images[*c->current_cell];
    if (b->house_size == 0) {
        return;
    }
    if (status == 1) {
        (void)pharaoh_image_draw(c->images, *c->sickness_image, marker_x, y);
    } else if (status == 2) {
        (void)pharaoh_image_draw(c->images, *c->frog_image, marker_x, y);
    }
}
