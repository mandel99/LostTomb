#include "pharaoh/commerce/buyer_next_stop.h"
#include <string.h>

/* 0x00495E10; kept out of line like the native callee of 0x00496060. */
__declspec(noinline) void pharaoh_buyer_choose_next_goods(const PharaohBuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source)
{
    PharaohWalkerQueryRecord *w = &c->dispatch->walkers[walker];
    if (w->reserved_093[0] < 3) {
        int32_t need[4];
        for (int32_t i=0;i<4;i++) {
            int32_t category=w->carried_goods[i];
            need[i]=0;
            if (category != -1) {
                int16_t stock;
                memcpy(&stock,(const uint8_t *)&c->buildings[bazaar]+0x56+(ptrdiff_t)category*2,2);
                need[i]=(int32_t)((uint32_t)400-(uint32_t)stock-(uint32_t)w->buyer_amounts[i]);
            }
        }
        int32_t index=pharaoh_hundreds_max_index(need);
        c->release_previous(walker,source);
        while (index!=-1) {
            int32_t building=c->source_by_resource[w->carried_goods[index]];
            if (building>0) {
                (void)pharaoh_buyer_set_destination(c->destination,walker,building);
                return;
            }
            need[index]=0;
            index=pharaoh_hundreds_max_index(need);
        }
    }
    pharaoh_buyer_finish_shopping(c->dispatch,walker);
}

/* 0x00495F00; kept out of line like the native callee of 0x00496060. */
__declspec(noinline) void pharaoh_buyer_choose_next_food(const PharaohBuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source)
{
    PharaohWalkerQueryRecord *w = &c->dispatch->walkers[walker];
    if (w->reserved_093[0] < 3) {
        int32_t need[4];
        for (int32_t i=0;i<4;i++) {
            int32_t category=w->carried_goods[i];
            need[i]=0;
            if (category != -1) {
                int16_t stock;
                memcpy(&stock,(const uint8_t *)&c->buildings[bazaar]+0x56+(ptrdiff_t)category*2,2);
                need[i]=(int32_t)((uint32_t)(category==0?800:600)-(uint32_t)stock-(uint32_t)w->buyer_amounts[i]);
            }
        }
        int32_t index=pharaoh_hundreds_max_index(need);
        c->release_previous(walker,source);
        while (index!=-1) {
            int32_t building=c->source_by_resource[w->carried_goods[index]];
            if (building>0) {
                (void)pharaoh_buyer_set_destination(c->destination,walker,building);
                return;
            }
            need[index]=0;
            index=pharaoh_hundreds_max_index(need);
        }
    }
    pharaoh_buyer_finish_shopping(c->dispatch,walker);
}

/* 0x00496060 */
void pharaoh_buyer_dispatch_and_choose_next(const PharaohBuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source)
{
    uint8_t food=0;
    int32_t current=*c->dispatch->current_walker;
    for (int32_t i=0;i<4;i++) {
        uint32_t category=(uint32_t)c->dispatch->walkers[current].carried_goods[i];
        if (category<=7) {
            (void)pharaoh_buyer_dispatch_food(c->dispatch,walker,bazaar,source,i);
            food=1;
            current=*c->dispatch->current_walker;
        } else if (category<=11) {
            (void)pharaoh_buyer_dispatch_goods(c->dispatch,walker,bazaar,source,i);
            current=*c->dispatch->current_walker;
        }
    }
    PharaohWalkerQueryRecord *w=&c->dispatch->walkers[walker];
    uint8_t *count=&w->reserved_093[0];
    memcpy((uint8_t *)w+0xac+(size_t)*count*4,&source,4);
    *count=(uint8_t)(*count+1u);
    if (food) pharaoh_buyer_choose_next_food(c,walker,bazaar,source);
    else pharaoh_buyer_choose_next_goods(c,walker,bazaar,source);
}
