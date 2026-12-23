#include "commerce/TradeModeLive.h"
#include "commerce/TradeIds.h"
#include "scenario/PlayerRecord.h"
/* The native WORD index of tradeStatus[resource] for the player, live in EAX. */
static uint32_t NativeIndex(int32_t player,int32_t resource){return (uint32_t)player*(uint32_t)(sizeof(CityRecord)/sizeof(int16_t))+(uint32_t)resource;}
/* 0x005599C0 */
uint32_t TradeDisableUnavailableMode(const TradeModeContext *c,int32_t resource)
{
    int32_t player=*c->currentPlayer;
    CityRecord *p=&c->players[player];
    int16_t mode=p->tradeStatus[resource];
    if(mode==TradeStatusImport || mode==TradeStatusImportAsNeeded){
        if(!EmpireCanImportResource(c->cities,c->routeLimits,resource,p->raTradeBonusMonths,p->raTradePenaltyMonths,p->raTradeMinorPenaltyMonths)){
            c->players[*c->currentPlayer].tradeStatus[resource]=0;
            return 1;
        }
        player=*c->currentPlayer;
        p=&c->players[player];
    }
    mode=p->tradeStatus[resource];
    uint32_t eax=(NativeIndex(player,resource)&0xffff0000u)|(uint16_t)mode;
    if(mode==TradeStatusExport || mode==TradeStatusExportSurplus){
        eax=EmpireCanExportResource(c->cities,c->routeLimits,resource,p->raTradeBonusMonths,p->raTradePenaltyMonths,p->raTradeMinorPenaltyMonths);
        if(!eax){
            player=*c->currentPlayer;
            c->players[player].tradeStatus[resource]=0;
            return (NativeIndex(player,resource)&0xffffff00u)|1u;
        }
    }
    return eax&0xffffff00u; /* native XOR AL,AL, not XOR EAX,EAX */
}
