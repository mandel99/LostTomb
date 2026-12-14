#include "commerce/LuxuryGoods.h"

#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "events/EventQueries.h"
#include <string.h>
#include "commerce/TradeIds.h"
#include "commerce/EmpireQueries.h"



int32_t EmpireCountLuxuryGoodsKinds(
    const LuxuryGoodsContext *context,
    int32_t counts[LuxuryKindCount])
{
    int32_t total = 0;
    size_t cityId;

    for (cityId = 1; cityId < LuxuryCityLimit; ++cityId) {
        const EmpireCityRecord *city = &context->cities[cityId];
        int32_t resource;
        int16_t tradeMode;

        if (city->inUse == 0 || city->isOpen == 0)
            continue;
        tradeMode = (context->players +
            *context->currentPlayer)->tradeStatus[LuxuryGoods];
        if (tradeMode != 1 && tradeMode != TradeStatusImportAsNeeded)
            continue;
        if (city->sells[LuxuryGoods] == 0 ||
            context->cityHasTradeLimit(context->userData,
                (int32_t)cityId, LuxuryGoods) == 0)
            continue;

        resource = context->cultures[city->nameId][1];
        ++counts[resource - LuxuryResourceFirst];
    }

    for (cityId = 0; cityId < LuxuryKindCount; ++cityId) {
        if (counts[cityId] != 0)
            ++total;
    }
    return total;
}
