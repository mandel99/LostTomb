#include "map/GridReset.h"
#include "core/MemoryFill.h"
/* 0x0046FA40 */
void MapGridsClearAll(const MapGridResetContext *c)
{
    static const uint32_t sizes[MapResetGridCount] = {
        0x32c40,0xcb10,0x19620,0x32c40,0xcb10,0xcb10,0x19620,0xcb10,0xcb10,
        0xcb10,0xcb10,0xcb10,0x19620,0xcb10,0xcb10,0xcb10,0xcb10,0xcb10
    };
    static const int32_t counts[MapResetImageTableCount] = {
        48,48,24,48,15,14,17,17,17,48,16
    };
    int32_t i;
    for (i = 0; i < MapResetGridCount; ++i)
        MemoryFillBytes((uint32_t *)c->grids[i], sizes[i], 0);
    for (i = 0; i < 0x32c4; ++i) c->distanceGrid[i] = UINT32_MAX;
    c->floodsReset(c->user);
    for (i = 0; i < MapResetImageTableCount; ++i)
        c->imageContextReset(c->user, c->imageTables[i], counts[i]);
    c->terrainInitializeOutside(c->user);
    c->randomInit(c->user);
    c->alternateTerrainInit(c->user);
}
