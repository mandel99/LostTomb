#include "walker/FishingTradeLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
_Static_assert(sizeof(WalkerPhraseResource)==0x58 && offsetof(WalkerPhraseResource,secondTraderId)==4,"resource stride");
_Static_assert(sizeof(WalkerQueryRecord)==0x184 && offsetof(WalkerQueryRecord,destinationPayload074)==0x74,"walker payload");
_Static_assert(sizeof(BuildingTypeRecord)==0x108 && offsetof(BuildingTypeRecord,runtimeValueB4)==0xb4,"boat ID");
/* 0x00495840 */
int32_t FishingTradeSelectDestination(const FishingTradeLive *c,int32_t buildingId)
{
    const BuildingTypeRecord *b=&c->buildings[buildingId];
    int32_t boatId=b->runtimeValueB4;
    if (!boatId) return 0;
    WalkerQueryRecord *boat=&c->walkers[boatId];
    if (boat->actionState!=FishingBoatActionFishing || (int16_t)boat->destinationPayload074<=0) return 0;
    if ((int32_t)c->resources[boat->traderRecordId].secondTraderId>=12) return 0;
    WalkerQueryRecord *w=&c->walkers[*c->currentWalker];
    int32_t dest=c->selectDestination(c->user,w->x,w->y,boat->reserved06e[0],b->distanceFromEntry,b->roadNetworkId);
    if (!dest) return 0;
    w=&c->walkers[*c->currentWalker];
    int16_t y=(int16_t)*c->resultY;
    w->entertainmentBuildingId=(int16_t)dest;
    int16_t x=(int16_t)*c->resultX;
    w->waitTicks=0;
    /* The native code allows subtracting four from a positive value below four. */
    boat->destinationPayload074=(uint16_t)(boat->destinationPayload074-4u);
    w->actionState=TradeShipActionToDock;
    w->destinationX=x;
    int32_t player=*c->currentPlayer;
    w->destinationY=y;
    w->resourceId=(uint8_t)(((const ScenarioPlayerRuntime *)(const void *)c->players+player)->tradeImportResource);
    return 1;
}
