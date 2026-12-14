#pragma once
#include <stdint.h>
#include <stddef.h>
#include "commerce/BuyerDispatch.h"
#include "commerce/BuyerDestination.h"
#include "core/IntegerClamp.h"
#include "building/TypeQueries.h"

typedef struct BuyerNextStopBindings {
    const BuyerDispatchContext *dispatch;
    const BuyerDestinationContext *destination;
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *sourceByResource; /* 0x0089B6D8 */
    void (*releasePrevious)(int32_t walker,int32_t building); /* 0x00456760 */
} BuyerNextStopBindings;

/* 0x00495E10 */
void BuyerChooseNextGoods(const BuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source);
/* 0x00495F00 */
void BuyerChooseNextFood(const BuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source);
/* 0x00496060 */
void BuyerDispatchAndChooseNext(const BuyerNextStopBindings *c,int32_t walker,int32_t bazaar,int32_t source);
