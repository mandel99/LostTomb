#include "map/FertilityRefreshAll.h"
/* 0x00489030 */
void MapFertilityRefreshAll(const FertilityRefreshContext *c)
{
    int32_t y1 = (int32_t)((uint32_t)*c->height - 1u);
    int32_t x1 = (int32_t)((uint32_t)*c->width - 1u);
    c->refreshRegion(c->userData, 0, 0, x1, y1, 1);
}
