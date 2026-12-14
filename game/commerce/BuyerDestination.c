#include "commerce/BuyerDestination.h"
#include "walker/WalkerActionIds.h"
/* 0x00495C10 */
uint32_t BuyerSetDestination(const BuyerDestinationContext *c,int32_t walker,int32_t building)
{
    WalkerQueryRecord *w=&c->walkers[walker];
    const BuildingTypeRecord *b=&c->buildings[building];
    w->actionState=MarketBuyerActionToSource;
    w->entertainmentBuildingId=(int16_t)building; /* native +0x5e */
    w->direction=WalkerDirectionTop;
    if(MapHasRoadAccess(c->road,b->x,b->y,b->size) ||
       MapHasRoadAccess(c->road,b->x,b->y,3)) {
        w->destinationX=(int16_t)c->road->resultX;
        w->destinationY=(int16_t)c->road->resultY;
    } else {
        w->actionState=MarketBuyerActionReturnHome;
        w->destinationX=w->sourceX;
        w->destinationY=w->sourceY;
    }
    return 0; /* full EAX is zero on every native branch */
}
