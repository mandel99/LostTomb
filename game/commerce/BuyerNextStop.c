#include "commerce/BuyerNextStop.h"
#include <string.h>

/* 0x00495E10; kept out of line like the native callee of 0x00496060. */
__declspec(noinline) void BuyerChooseNextGoods(const BuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source)
{
    WalkerQueryRecord *w = &c->dispatch->walkers[walker];
    if (w->buyerSourceCount < 3) {
        int32_t need[4];
        for (int32_t i=0;i<4;i++) {
            int32_t category=w->carriedGoods[i];
            need[i]=0;
            if (category != -1) {
                const int16_t stock=c->buildings[bazaar].resourceStock[category];
                need[i]=(int32_t)((uint32_t)400-(uint32_t)stock-(uint32_t)w->buyerAmounts[i]);
            }
        }
        int32_t index=HundredsMaxIndex(need);
        c->releasePrevious(walker,source);
        while (index!=-1) {
            int32_t building=c->sourceByResource[w->carriedGoods[index]];
            if (building>0) {
                (void)BuyerSetDestination(c->destination,walker,building);
                return;
            }
            need[index]=0;
            index=HundredsMaxIndex(need);
        }
    }
    BuyerFinishShopping(c->dispatch,walker);
}

/* 0x00495F00; kept out of line like the native callee of 0x00496060. */
__declspec(noinline) void BuyerChooseNextFood(const BuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source)
{
    WalkerQueryRecord *w = &c->dispatch->walkers[walker];
    if (w->buyerSourceCount < 3) {
        int32_t need[4];
        for (int32_t i=0;i<4;i++) {
            int32_t category=w->carriedGoods[i];
            need[i]=0;
            if (category != -1) {
                const int16_t stock=c->buildings[bazaar].resourceStock[category];
                need[i]=(int32_t)((uint32_t)(category==0?800:600)-(uint32_t)stock-(uint32_t)w->buyerAmounts[i]);
            }
        }
        int32_t index=HundredsMaxIndex(need);
        c->releasePrevious(walker,source);
        while (index!=-1) {
            int32_t building=c->sourceByResource[w->carriedGoods[index]];
            if (building>0) {
                (void)BuyerSetDestination(c->destination,walker,building);
                return;
            }
            need[index]=0;
            index=HundredsMaxIndex(need);
        }
    }
    BuyerFinishShopping(c->dispatch,walker);
}

/* 0x00496060 */
void BuyerDispatchAndChooseNext(const BuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source)
{
    uint8_t food=0;
    int32_t current=*c->dispatch->currentWalker;
    for (int32_t i=0;i<4;i++) {
        uint32_t category=(uint32_t)c->dispatch->walkers[current].carriedGoods[i];
        if (category<=7) {
            (void)BuyerDispatchFood(c->dispatch,walker,bazaar,source,i);
            food=1;
            current=*c->dispatch->currentWalker;
        } else if (category<=11) {
            (void)BuyerDispatchGoods(c->dispatch,walker,bazaar,source,i);
            current=*c->dispatch->currentWalker;
        }
    }
    WalkerQueryRecord *w=&c->dispatch->walkers[walker];
    uint8_t *count=&w->buyerSourceCount;
    w->buyerSources[*count]=source;
    *count=(uint8_t)(*count+1u);
    if (food) BuyerChooseNextFood(c,walker,bazaar,source);
    else BuyerChooseNextGoods(c,walker,bazaar,source);
}
