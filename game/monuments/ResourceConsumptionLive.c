#include "monuments/ResourceConsumptionLive.h"
#include "building/BuildingTypeIds.h"
#include "monuments/Stages.h"
#include <string.h>

_Static_assert(sizeof(TradePrice) == 8, "native price stride");
/* Decoded from PE jump table 0x00493088 and selector bytes 0x00493090. */
static const uint8_t eligible[36] = {
    [1]=1,[8]=1,[10]=1,[13]=1,[15]=1,[17]=1,[18]=1,[19]=1,
    [20]=1,[23]=1,[24]=1,[25]=1,[26]=1,[28]=1,[30]=1
};
void MonumentConsumeMostValuableResource(const MonumentResourceConsumeContext *c)
{
    int32_t highestPrice = 0, selected = 0;
    for (int32_t i = 0; i < 36; ++i) {
        if (eligible[i] && c->amounts[i] != 0 && c->prices[i].buyPrice > highestPrice) {
            highestPrice = c->prices[i].buyPrice;
            selected = i;
        }
    }
    if (selected > 0) {
        /* Native DEC wraps, including INT32_MIN. */
        uint32_t value;
        memcpy(&value, &c->amounts[selected], sizeof(value));
        --value;
        memcpy(&c->amounts[selected], &value, sizeof(value));
    }
    if (MonumentResourcesComplete(c->amounts, c->required) != 0)
        return;
    for (int32_t id = 1; id < *c->highestBuildingId; ++id) {
        switch (c->buildings[id].buildingType) {
        case SmallRoyalTomb: RoyalTombUpdateMap(c->smallRoyalTomb,id); break;
        case MediumRoyalTomb: RoyalTombUpdateMap(c->mediumRoyalTomb,id); break;
        case LargeRoyalTomb: RoyalTombUpdateMap(c->largeRoyalTomb,id); break;
        case GrandRoyalTomb: RoyalTombUpdateMap(c->grandRoyalTomb,id); break;
        default: break;
        }
    }
}
int64_t BuildingTypeScaledValue(const BuildingRecord *buildings, int32_t buildingId)
{
    /* PE binary64 constants: 67.0 at 0x0056F6D0, 0.5 at 0x0056F690.
       Native returns trunc(67 / (type == 0xcf ? 10 : 18) + 0.5) in EDX:EAX.
       Both outcomes are stable under all x87 rounding modes; FP status flags
       are not reproduced by this integer equivalent. */
    return buildings[buildingId].buildingType == SmallObelisk ? INT64_C(7) : INT64_C(4);
}
