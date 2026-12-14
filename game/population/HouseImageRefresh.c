/* Selected house image refresh. */
#include "population/HouseImageRefresh.h"
#include "population/HouseFreezeIds.h"

int32_t HouseRefreshSelectedImage(const HouseImageRefreshContext *c)
{
    const int32_t id = *c->houseId;

    if (*c->housesFrozen == HousesThawed) {
        return 0;
    }
    if (c->buildings[id].houseIsMerged == 0) {
        HouseChangeTypeImage(c->surface, c->images, id, c->buildings[id].buildingType);
    }
    return 1;
}
