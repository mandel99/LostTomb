#include "commerce/DeliveryFinishLive.h"
#include "walker/WalkerActionIds.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
_Static_assert(offsetof(BuildingTypeRecord,destinationPayloadTotal)==0x106,"payload total");
_Static_assert(offsetof(WalkerQueryRecord,entertainmentBuildingId)==0x5e,"delivery destination");
static int UsesResourceModel(int32_t type){
    if(type>=0x6e&&type<=0x72)return 1;
    switch(type){case 0x20:case 0x2f:case 0x33:case 0x35:case 0x4a:case 0xb1:case 0xb2:case 0xbb:case 0xbc:case 0xbd:case 0xc2:case 0xcb:case 0xcc:case 0xcd:case 0xe2:case 0xe7:case 0xe8:case 0xe9:return 1;default:return 0;}
}
/* Native jump table at 0048B22C, keys 1..26. */
static const int8_t resourceMap[26]={16,-1,24,20,11,25,12,10,14,18,22,23,9,28,21,17,29,30,-1,32,2,8,31,13,33,34};
void DeliveryFinishLive(DeliveryFinishLiveState *c,int32_t amount,uint32_t walker,uint32_t mode){
    WalkerQueryRecord *w=&c->destination->walkers[walker];BuildingTypeRecord *b=&c->buildings[w->entertainmentBuildingId];
    if(UsesResourceModel(b->buildingType)){
        int32_t resource=b->secondaryResourceModel;int32_t mapped=resource>=1&&resource<=26?resourceMap[resource-1]:-1;
        if(b->buildingType==Brickworks&&w->resourceId==mapped)b->destinationPayloadTotal=(int16_t)((uint16_t)b->destinationPayloadTotal-1u);
        else b->destinationWalkerCount=(int16_t)((uint16_t)b->destinationWalkerCount-1u);
    }else if(b->buildingType==Granary){b->destinationWalkerCount=(int16_t)((uint16_t)b->destinationWalkerCount-1u);b->destinationPayloadTotal=(int16_t)((uint16_t)b->destinationPayloadTotal-w->destinationPayload074);}
    if(amount==(int16_t)w->destinationPayload074){w->actionState=CartPusherActionReturning;w->waitTicks=0;w->destinationX=w->sourceX;w->destinationY=w->sourceY;w->destinationPayload074=0;return;}
    w->destinationPayload074=(uint16_t)(w->destinationPayload074-(uint32_t)amount);
    uint32_t target=DeliveryChooseDestinationLive(c->destination,walker,mode);
    if(!target){w->actionState=CartPusherActionWaiting;w->waitTicks=0;return;}
    switch(c->buildings[target].buildingType){case Granary:case GranaryUp:w->actionState=CartPusherActionToGranary;break;case StorageYard:case StorageRoom:case StorageYardUp:w->actionState=CartPusherActionToStorageYard;break;case Recruiter:w->actionState=CartPusherActionToRecruiter;break;default:w->actionState=CartPusherActionToWorkshop;break;}
    int16_t x=(int16_t)*c->resultX;w->waitTicks=0;int16_t y=(int16_t)*c->resultY;w->destinationX=x;w->destinationY=y;
}
