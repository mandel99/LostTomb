#include "pharaoh/monuments/resource_consumption_live.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/monuments/stages.h"
#include <string.h>

_Static_assert(sizeof(PharaohTradePrice) == 8, "native price stride");
/* Decoded from PE jump table 0x00493088 and selector bytes 0x00493090. */
static const uint8_t eligible[36] = {
    [1]=1,[8]=1,[10]=1,[13]=1,[15]=1,[17]=1,[18]=1,[19]=1,
    [20]=1,[23]=1,[24]=1,[25]=1,[26]=1,[28]=1,[30]=1
};
void pharaoh_monument_consume_most_valuable_resource(const PharaohMonumentResourceConsumeContext *c)
{
    int32_t highest_price = 0, selected = 0;
    for (int32_t i = 0; i < 36; ++i) {
        if (eligible[i] && c->amounts[i] != 0 && c->prices[i].buy_price > highest_price) {
            highest_price = c->prices[i].buy_price;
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
    if (pharaoh_monument_resources_complete(c->amounts, c->required) != 0)
        return;
    for (int32_t id = 1; id < *c->highest_building_id; ++id) {
        switch (c->buildings[id].building_type) {
        case BuildingSmallRoyalTomb: pharaoh_royal_tomb_update_map(c->tomb_e5,id); break;
        case BuildingMediumRoyalTomb: pharaoh_royal_tomb_update_map(c->tomb_ea,id); break;
        case BuildingLargeRoyalTomb: pharaoh_royal_tomb_update_map(c->tomb_eb,id); break;
        case BuildingGrandRoyalTomb: pharaoh_royal_tomb_update_map(c->tomb_ec,id); break;
        default: break;
        }
    }
}
int64_t pharaoh_building_type_scaled_value(const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    /* PE binary64 constants: 67.0 at 0x0056F6D0, 0.5 at 0x0056F690.
       Native returns trunc(67 / (type == 0xcf ? 10 : 18) + 0.5) in EDX:EAX.
       Both outcomes are stable under all x87 rounding modes; FP status flags
       are not reproduced by this integer equivalent. */
    return buildings[building_id].building_type == BuildingSmallObelisk ? INT64_C(7) : INT64_C(4);
}
