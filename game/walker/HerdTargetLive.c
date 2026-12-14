#include "walker/HerdTargetLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include <string.h>
#include "walker/WalkerStateIds.h"
/* 0x004A2320 */
int32_t HerdFindReachableTarget(const HerdTargetContext *c,int32_t x,int32_t y,int32_t maximumLength)
{
    int32_t targets[30],ids[30],count=0;
    for(int32_t i=1;i<2000;++i){
        const WalkerQueryRecord *w=&c->walkers[i];
        if(w->state!=WalkerStateAlive || !(uint8_t)WalkerTypeIsHerdAnimal(w->type))continue;
        if(w->actionState==WalkerActionDying || w->actionState==AnimalActionKilled)continue;
        const int32_t reservation=w->hunterBuildingId;
        if(reservation && reservation!=c->walkers[*c->currentWalker].buildingId)continue;
        ids[count]=i;
        targets[count]=(int32_t)((uint32_t)*c->mapOrigin+(uint32_t)(int32_t)w->x+(uint32_t)((int32_t)w->y*228));
        if(++count==30)break;
    }
    if(!count)return 0;
    int32_t selected=MapRouteFindLandFallback(c->routing,x,y,targets,count);
    if(!selected)return 0;
    int32_t current=*c->currentWalker;
    if(c->walkers[current].routeLength>maximumLength)return 0;
    WalkerDetachSlotLink(c->walkers,c->slotWalkers,current);
    return ids[selected-1];
}
