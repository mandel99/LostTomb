#include "map/FerryRouting.h"
#include <stddef.h>

_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,linkedFerryBuildingId)==196 &&
    offsetof(BuildingTypeRecord,ferryQueueId)==202 &&
    sizeof(FerryQueueRecord)==224 &&
    sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,actionStateBeforeWait)==16 &&
    offsetof(WalkerQueryRecord,actionState)==56,
    "native ferry queues and actor fields");

void FerryQueueRelease(FerryContext *c,int32_t building)
{
    const uint32_t id=c->buildings[building].ferryQueueId;
    RingQueue *const queue=&c->queues[id].queue;
    if(RingQueueSize(queue)!=0){
        if(RingQueueSize(queue)>0){
            int32_t iteration=0;
            do{
                const int32_t actor=RingQueuePop(queue);
                c->walkers[actor].actionState=c->walkers[actor].actionStateBeforeWait;
                WalkerDetachSlotLink(c->walkers,c->slotWalkers,actor);
                ++iteration;
            }while(iteration<RingQueueSize(queue));
        }
        RingQueueClear(queue);
    }
}

void FerryQueuesRelease(FerryContext *c,int32_t building)
{
    const int32_t linked=c->buildings[building].linkedFerryBuildingId;
    FerryQueueRelease(c,building);
    if(linked>0) FerryQueueRelease(c,linked);
}
