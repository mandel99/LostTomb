#include "monuments/PyramidLevelWaitLive.h"
#include <stddef.h>
_Static_assert(offsetof(WalkerQueryRecord,waitTicks)==0x36 && offsetof(WalkerQueryRecord,destinationX)==0x24 && offsetof(BuildingTypeRecord,pyramidWorkerId64)==0x64,"native worker layout");
/* 0x004F4440: AL is the boolean result; upper EAX bits are unspecified. */
uint8_t PyramidLevelWaitLive(PyramidLevelWaitLiveState *c,int32_t walkerId)
{
    WalkerQueryRecord *walker=&c->walkers[walkerId];
    const uint32_t cell=(uint32_t)*c->gridStart+(uint32_t)(int32_t)walker->x+228u*(uint32_t)(int32_t)walker->y;
    const int32_t building=c->buildingGrid[cell];
    if (building==0) return 0;
    const int32_t delay=PyramidTileStorageCapacity(c->buildings,c->buildingGrid,cell,*c->pyramidStyle,c->regularTables,c->styleFiveTables);
    walker->waitTicks=(int16_t)((uint16_t)walker->waitTicks+1u);
    if (walker->waitTicks<delay) return 1;
    (void)PyramidLevelTile(c->construction,walker->destinationX,walker->destinationY);
    c->buildings[building].pyramidWorkerId64=0;
    return 0;
}
