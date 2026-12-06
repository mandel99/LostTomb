#ifndef PHARAOH_COMMERCE_BUYER_NEXT_STOP_H
#define PHARAOH_COMMERCE_BUYER_NEXT_STOP_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/commerce/buyer_dispatch.h"
#include "pharaoh/commerce/buyer_destination.h"
#include "pharaoh/core/integer_clamp.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohBuyerNextStopBindings {
    const PharaohBuyerDispatchContext *dispatch;
    const PharaohBuyerDestinationContext *destination;
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *source_by_resource; /* 0x0089B6D8 */
    void (*release_previous)(int32_t walker,int32_t building); /* 0x00456760 */
} PharaohBuyerNextStopBindings;

/* 0x00495E10 */
void pharaoh_buyer_choose_next_goods(const PharaohBuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source);
/* 0x00495F00 */
void pharaoh_buyer_choose_next_food(const PharaohBuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source);
/* 0x00496060 */
void pharaoh_buyer_dispatch_and_choose_next(const PharaohBuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source);
#endif
