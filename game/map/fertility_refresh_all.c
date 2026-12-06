#include "pharaoh/map/fertility_refresh_all.h"
/* 0x00489030 */
void pharaoh_map_fertility_refresh_all(const PharaohFertilityRefreshContext *c)
{
    int32_t y1 = (int32_t)((uint32_t)*c->height - 1u);
    int32_t x1 = (int32_t)((uint32_t)*c->width - 1u);
    c->refresh_region(c->user_data, 0, 0, x1, y1, 1);
}
