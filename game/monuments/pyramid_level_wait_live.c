#include "pharaoh/monuments/pyramid_level_wait_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,wait_ticks)==0x36 && offsetof(PharaohWalkerQueryRecord,destination_x)==0x24 && offsetof(PharaohBuildingTypeRecord,pyramid_worker_id_64)==0x64,"native worker layout");
/* 0x004F4440: AL is the boolean result; upper EAX bits are unspecified. */
uint8_t pharaoh_pyramid_level_wait_live(PharaohPyramidLevelWaitLive *c,int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker=&c->walkers[walker_id];
    const uint32_t cell=(uint32_t)*c->grid_start+(uint32_t)(int32_t)walker->x+228u*(uint32_t)(int32_t)walker->y;
    const int32_t building=c->building_grid[cell];
    if (building==0) return 0;
    const int32_t delay=pharaoh_pyramid_tile_storage_capacity(c->buildings,c->building_grid,cell,*c->pyramid_style,c->regular_tables,c->style_five_tables);
    walker->wait_ticks=(int16_t)((uint16_t)walker->wait_ticks+1u);
    if (walker->wait_ticks<delay) return 1;
    (void)pharaoh_pyramid_level_tile(c->construction,walker->destination_x,walker->destination_y);
    c->buildings[building].pyramid_worker_id_64=0;
    return 0;
}
