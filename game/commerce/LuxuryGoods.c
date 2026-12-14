#include "commerce/LuxuryGoods.h"

#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "events/EventQueries.h"
#include <string.h>
#include "commerce/TradeIds.h"


_Static_assert(sizeof(LuxuryTradeCity) == 106,
    "native empire city record stride");
_Static_assert(offsetof(LuxuryTradeCity, cultureId) == 3,
    "native empire city culture field");
_Static_assert(offsetof(LuxuryTradeCity, trading) == 5,
    "native empire city trading field");
_Static_assert(offsetof(LuxuryTradeCity, sellsLuxuryGoods) == 61,
    "native empire city luxury field");

int32_t EmpireCountLuxuryGoodsKinds(
    const LuxuryGoodsContext *context,
    int32_t counts[LuxuryKindCount])
{
    int32_t total = 0;
    size_t cityId;

    for (cityId = 1; cityId < LuxuryCityLimit; ++cityId) {
        const LuxuryTradeCity *city = &context->cities[cityId];
        int32_t resource;
        int16_t tradeMode;

        if (city->inUse == 0 || city->trading == 0)
            continue;
        tradeMode = ((const ScenarioPlayerRuntime *)(const void *)context->players +
            *context->currentPlayer)->tradeStatus[LuxuryGoods];
        if (tradeMode != 1 && tradeMode != TradeStatusImportAsNeeded)
            continue;
        if (city->sellsLuxuryGoods == 0 ||
            context->cityHasTradeLimit(context->userData,
                (int32_t)cityId, LuxuryGoods) == 0)
            continue;

        resource = context->cultures[city->cultureId][1];
        ++counts[resource - LuxuryResourceFirst];
    }

    for (cityId = 0; cityId < LuxuryKindCount; ++cityId) {
        if (counts[cityId] != 0)
            ++total;
    }
    return total;
}
