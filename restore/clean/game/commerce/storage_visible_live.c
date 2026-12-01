#include "pharaoh/commerce/storage_visible_live.h"
#include "pharaoh/core/static_objects.h"
int32_t pharaoh_storage_visible_resource_count(const PharaohStorageVisibleContext *c)
{
    const int16_t type = c->buildings[*c->selected_building].building_type;
    if (type == 0x48 || type == 0xc1) {
        const int32_t visible = pharaoh_storage_orders_visible_rows(*c->display_mode);
        const int32_t count = *c->resource_count;
        /* Native calls the visible-row function twice on this branch. */
        if (visible < count)
            return pharaoh_storage_orders_visible_rows(*c->display_mode);
        return count;
    }
    if (type != 0x46 && type != 0xbe)
        return *c->other_count;
    int32_t count = 0;
    for (int32_t i = 0; i < *c->resource_count; ++i)
        if (pharaoh_native_type_is_supported_005013a0(c->resources[i]) != 0)
            ++count;
    return count;
}
