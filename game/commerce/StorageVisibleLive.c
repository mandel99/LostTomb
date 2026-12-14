#include "commerce/StorageVisibleLive.h"
#include "core/StaticObjects.h"
#include "building/BuildingTypeIds.h"
int32_t StorageVisibleResourceCount(const StorageVisibleContext *c)
{
    const int16_t type = c->buildings[*c->selectedBuilding].buildingType;
    if (type == StorageYard || type == StorageYardUp) {
        const int32_t visible = StorageOrdersVisibleRows(*c->displayMode);
        const int32_t count = *c->resourceCount;
        /* Native calls the visible-row function twice on this branch. */
        if (visible < count)
            return StorageOrdersVisibleRows(*c->displayMode);
        return count;
    }
    if (type != Bazaar && type != BazaarUp)
        return *c->otherCount;
    int32_t count = 0;
    for (int32_t i = 0; i < *c->resourceCount; ++i)
        if (NativeTypeIsSupported005013a0(c->resources[i]) != 0)
            ++count;
    return count;
}
