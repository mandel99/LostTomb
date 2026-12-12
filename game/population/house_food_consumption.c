/* Monthly house food consumption. */
#include "pharaoh/population/house_food_consumption.h"
#include "pharaoh/commerce/resource_ids.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_state_ids.h"

static PharaohScenarioPlayerRuntime *player(const PharaohHouseFoodContext *c)
{
    return (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
}

/* house_food_types views the house model rows from their food_types field (0x0070CDF4). */
static int32_t house_food_types(const PharaohHouseFoodContext *c, int32_t level)
{
    return ((const PharaohHouseModel *)(const void *)(c->house_food_types
        - offsetof(PharaohHouseModel, food_types)) + level)->food_types;
}

/* Index -1 addresses the WORD before the inventory, as the native table lookup does. */
static int16_t *house_stock(PharaohBuildingTypeRecord *b, int32_t index)
{
    return index < 0 ? &b->house_stock_before_inventory : &b->house_inventory[index];
}


static int32_t inventory_index(int32_t resource)
{
    if (resource >= 1 && resource <= 8) {
        return resource - 1;
    }
    switch (resource) {
    case ResourcePottery: return 9;
    case ResourceBeer: return 8;
    case ResourceLinen: return 10;
    case ResourceLuxuryGoods: return 11;
    default: return -1;
    }
}

void pharaoh_house_food_consumption(const PharaohHouseFoodContext *c,
    const PharaohHouseFoodOperations *o)
{
    int32_t rate, total = 0;
    PharaohScenarioPlayerRuntime *p;

    o->rebuild_food(o->user_data, *c->current_player);
    p = player(c);
    p->prosperity_supply_level = 0;
    p->native_value_0020 = 0;
    rate = o->consumption_rate(o->user_data, *c->current_player);
    player(c)->prosperity_supply_level = 1;
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *b = (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
        int32_t types, amount;
        if (b->state != BuildingStateInUse || b->house_size == 0) {
            continue;
        }
        types = house_food_types(c, b->subtype);
        amount = pharaoh_adjust_by_percentage(b->house_population, rate);
        if (types > 1) {
            amount /= types;
        }
        b->house_food_variety = 0;
        if (*c->editor_active != 0) {
            b->house_inventory[0] = (int16_t)amount;
            b->house_food_variety = 1;
            player(c)->food_types_available = 1;
            continue;
        }
        if (types <= 0) {
            continue;
        }
        for (int32_t i = 0; i < *c->food_count; ++i) {
            int16_t *slot;
            int16_t stock;
            if (c->food_resources[i] == 0) {
                continue;
            }
            slot = house_stock(b, inventory_index(c->food_resources[i]));
            stock = *slot;
            if (stock >= amount) {
                *slot = (int16_t)(stock - amount);
                total += amount;
                ++b->house_food_variety;
            } else if (stock != 0) {
                *slot = 0;
                total += amount;
                ++b->house_food_variety;
            }
            p = player(c);
            if (p->prosperity_supply_level < (int32_t)b->house_food_variety) {
                p->prosperity_supply_level = b->house_food_variety;
            }
            if (types <= (int32_t)b->house_food_variety) {
                break;
            }
        }
    }
    p = player(c);
    p->food_consumed_last_month = total;
    p->food_produced_last_month = p->food_produced_this_month;
    p->food_produced_this_month = 0;
}
