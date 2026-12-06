/* Storage capacity probe. */
#include "pharaoh/commerce/undo_store_probe.h"

int32_t pharaoh_city_undo_probe_store_capacity(const PharaohCityUndoStorageContext *c,
    int32_t unused, int32_t resource)
{
    (void)unused;
    return pharaoh_city_undo_store_anywhere(c, resource, 1000000, 1);
}
