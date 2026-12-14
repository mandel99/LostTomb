#include "population/Displaced.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,waitTicks)==0x36 &&
    offsetof(WalkerQueryRecord,actionState)==0x38 &&
    offsetof(WalkerQueryRecord,displacedPeople)==0x64,
    "native displaced actor fields");

/* Complete native00459020, reused from the whole DisplacedPopulation C. */
void CitySpawnDisplacedPopulation(
    const DisplacedPopulationContext *c,int32_t player,
    int32_t x,int32_t y,int32_t people)
{
    c->walkerCreate->tileGridBaseOffset=*c->mapOrigin;
    const int32_t id=WalkerCreate(
        c->walkerCreate,(uint8_t)player,Homeless,x,y,WalkerDirectionTop);
    WalkerQueryRecord *walker=&c->walkerCreate->walkers[id];
    walker->actionState=MigrantActionStart;
    walker->waitTicks=0;
    walker->displacedPeople=(uint8_t)people;
    CityPopulationRemoveHomeless(c,player,people);
}
