#include "walker/TransportUnloadLive.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerStateIds.h"
static void Position(WalkerQueryRecord *a,int32_t x,int32_t y,int32_t origin)
{
    a->previousX=(int16_t)x;a->x=(int16_t)x;
    a->previousY=(int16_t)y;a->y=(int16_t)y;
    a->gridOffset=(int32_t)((uint32_t)origin+(uint32_t)x+(uint32_t)y*228u);
    a->crossCountryX=(int16_t)(a->x*15);a->crossCountryY=(int16_t)(a->y*15);
}
void TransportUnloadLive(const TransportUnloadLiveState *c,int32_t ship,int32_t building)
{
    int32_t group=c->walkers[ship].formationId;
    int32_t count=WalkerFormationPositiveCount(c->walkers,ship,(const int32_t (*)[11])c->passengers);
    for(int32_t i=0;i<count;i++){
        int32_t id=c->passengers[group][i];c->passengers[group][i]=-1;
        WalkerQueryRecord *a=&c->walkers[id];
        if(a->state!=WalkerStateAlive||a->actionState!=WalkerActionOnFerry)continue;
        const BuildingTypeRecord *b=&c->buildings[building];
        MapHasRoadAccess(c->road,b->x,b->y,2);
        Position(a,c->road->resultX,c->road->resultY,*c->gridOrigin);
        a->actionState=a->actionStateBeforeWait;a->progressOnTile=15;
        WalkerAttachToTile(c->tileChain,id);
        for(int32_t j=1;j<2000;j++){
            WalkerQueryRecord *p=&c->walkers[j];int32_t leader;
            switch(p->type){
                case CaravanDonkey:leader=CaravanLeaderOfDonkey(c->walkers,j);break;
                case DeliveryBoy:leader=DeliveryBoyFindBuyer(c->walkers,j);break;
                case Sled:case SledPuller:leader=WalkerTrainLeader(c->walkers,j);break;
                default:continue;
            }
            if(leader==id){Position(p,a->x,a->y,*c->gridOrigin);a->progressOnTile=15;WalkerAttachToTile(c->tileChain,j);}
        }
    }
}
