/* Selected house image refresh. */
#include "pharaoh/population/house_image_refresh.h"

int32_t pharaoh_house_refresh_selected_image(const PharaohHouseImageRefreshContext *c)
{
    const int32_t id = *c->house_id;

    if (*c->refresh_enabled == 0) {
        return 0;
    }
    if (c->buildings[id].house_is_merged == 0) {
        pharaoh_house_change_type_image(c->surface, c->images, id, c->buildings[id].building_type);
    }
    return 1;
}
