#include "building/DockAccess.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(BuildingTypeRecord) == 264 &&
    offsetof(BuildingTypeRecord, houseSize) == 5 &&
    offsetof(BuildingTypeRecord, farmWaterAccess) == 0x35,
    "shared native dock access fields");

uint32_t DockIsConnectedToOpenWater(
    const DockAccessContext *c, int32_t x, int32_t y)
{
    (void)WaterRoutingBuildDistance(c->water,
        *c->riverEntryX, *c->riverEntryY);
    return BuildingHasAccessNeighbor(c->access, x, y, 3) != 0;
}

void DocksRefreshWaterAccess(const DockAccessContext *c)
{
    (void)WaterRoutingBuildDistance(c->water,
        *c->riverEntryX, *c->riverEntryY);
    for (uint32_t id = 1; (int32_t)id <= *c->highestBuildingId; ++id) {
        BuildingTypeRecord *b = &c->buildings[id];
        if (b->state != BuildingStateInUse || b->houseSize != 0 ||
            (b->buildingType != Dock && b->buildingType != DockUp)) continue;
        b->farmWaterAccess = (uint8_t)
            (BuildingHasAccessNeighbor(c->access, b->x, b->y, 3) != 0);
    }
}
