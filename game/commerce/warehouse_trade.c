#include "pharaoh/commerce/warehouse_trade.h"

#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/simulation/finance_calendar.h"

enum {
    STATE_IN_USE = 1,
    ROAD_NONE = 0,
    ROAD_AT_FOOTPRINT = 1,
    ROAD_NEARBY = 2,
    ROAD_NEARBY_SIZE = 3,
    ROOM_CAPACITY = 400,
    YARD_ROOMS = 8,
    LOAD_AMOUNT = 100,
    EXPORT_BONUS_PERCENT = 150,
    CARAVAN_RESOURCE_LAST = 0x23,
    RESOURCE_BRICKS = 12,
    RESOURCE_POTTERY = 13,
    RESOURCE_BEER = 15,
    TUTORIAL_POTTERY_STORED = 9,
    TUTORIAL_BEER_STORED = 10,
    TUTORIAL_SCRIBE = 12,
    TUTORIAL_BRICKS_STORED = 13
};

static int is_yard(const PharaohBuildingTypeRecord *b)
{
    return b->building_type == PHARAOH_WAREHOUSE_YARD ||
        b->building_type == PHARAOH_WAREHOUSE_YARD_UPGRADED;
}

static void check_tutorial(const PharaohWarehouseTradeContext *context,
    const PharaohWarehouseCity *city, int32_t flag, int32_t prerequisite,
    int32_t resource, int32_t minimum)
{
    const PharaohTutorialCompletionContext *t = context->tutorial;
    if ((int32_t)*t->mission_id == t->rules[flag].mission_threshold &&
        t->flags[flag] == 0 && (prerequisite == 0 || t->flags[prerequisite] != 0) &&
        *t->advisor_override == 0 && (int32_t)city->storage_stored[resource] >= minimum) {
        pharaoh_tutorial_set_flag(t, flag);
    }
}

/* 0x0045AAE0: refresh yard road access and per-resource storage space/stock. */
void pharaoh_warehouse_rebuild_stock(PharaohWarehouseTradeContext *context, int32_t player)
{
    PharaohBuildingTypeRecord *buildings = context->buildings;
    PharaohWarehouseCity *city = &context->cities[player];
    const int32_t highest = *context->highest_building_id;

    for (int32_t resource = 0; resource < PHARAOH_WAREHOUSE_RESOURCE_COUNT; ++resource) {
        city->storage_space[resource] = 0;
        city->storage_stored[resource] = 0;
    }
    for (int32_t id = 1; id <= highest; ++id) {
        PharaohBuildingTypeRecord *yard = &buildings[id];
        if (yard->state != STATE_IN_USE || !is_yard(yard)) {
            continue;
        }
        yard->has_road_access = ROAD_NONE;
        if (pharaoh_map_has_road_access(context->road_access, yard->x, yard->y, yard->size)) {
            yard->has_road_access = ROAD_AT_FOOTPRINT;
        } else if (pharaoh_map_has_road_access(context->road_access, yard->x, yard->y,
                       ROAD_NEARBY_SIZE)) {
            yard->has_road_access = ROAD_NEARBY;
        }
    }
    for (int32_t id = 1; id <= highest; ++id) {
        PharaohBuildingTypeRecord *room = &buildings[id];
        uint8_t access;
        if (room->state != STATE_IN_USE || room->building_type != PHARAOH_WAREHOUSE_ROOM) {
            continue;
        }
        access = buildings[pharaoh_building_follow_link(buildings, id)].has_road_access;
        if (access == ROAD_NONE) {
            continue; /* an inaccessible yard leaves the room flag intact */
        }
        room->has_road_access = access;
        if (room->subtype == 0) {
            city->storage_space[0] += ROOM_CAPACITY;
        } else {
            const int32_t stock = room->storage_link_amount;
            city->storage_space[room->subtype] += (uint32_t)(ROOM_CAPACITY - stock);
            city->storage_stored[room->subtype] += (uint32_t)stock;
        }
    }
    check_tutorial(context, city, TUTORIAL_POTTERY_STORED, 0, RESOURCE_POTTERY, 200);
    check_tutorial(context, city, TUTORIAL_BEER_STORED, 0, RESOURCE_BEER, 300);
    check_tutorial(context, city, TUTORIAL_BRICKS_STORED, TUTORIAL_SCRIBE, RESOURCE_BRICKS, 800);
}

/* 0x0045AAA0 */
void pharaoh_warehouse_update_stock(PharaohWarehouseTradeContext *context)
{
    if (context->cities[1].in_use != 0) {
        pharaoh_warehouse_rebuild_stock(context, 1);
    }
}

/* 0x0045D010: a caravan buys one load of the last exportable resource. */
int32_t pharaoh_storage_trade_export(PharaohWarehouseTradeContext *context,
    int32_t player, int32_t building_id, int32_t trader)
{
    const PharaohBuildingTypeRecord *buildings = context->buildings;
    PharaohWarehouseCity *city = &context->cities[player];
    int32_t resource = 0;
    int32_t room_id = building_id;
    int32_t price;

    if (!is_yard(&buildings[building_id])) {
        return 0;
    }
    for (int32_t index = 0; index < YARD_ROOMS; ++index) {
        const PharaohBuildingTypeRecord *room;
        room_id = buildings[room_id].next_part_building_id;
        if (room_id <= 0) {
            continue;
        }
        room = &buildings[room_id];
        if (room->storage_link_amount > 0 &&
            pharaoh_walker_phrase_trade_can_export(context->trade_rules, (uint32_t)player,
                trader, room->subtype) != 0) {
            if (pharaoh_storageyard_resource_amount(buildings, building_id, room->subtype) <
                    LOAD_AMOUNT) {
                return 0;
            }
            resource = room->subtype;
        }
    }
    if (resource == 0) {
        return 0;
    }
    context->withdraw->withdrawn = context->cities[0].storage_space;
    context->withdraw->stored = context->cities[0].storage_stored;
    context->withdraw->city_cursor = &context->cities[0].storage_cursor;
    (void)pharaoh_storage_withdraw(context->withdraw, player, building_id, resource,
        LOAD_AMOUNT);
    price = context->prices[resource].sell_price;
    if (context->cities[*context->current_player].ra_exports_bonus_months < 1) {
        city->treasury += price;
        city->exports_this_year += price;
        return resource;
    }
    /* Native reads the price twice and scales each read separately. */
    city->treasury += pharaoh_adjust_by_percentage(price, EXPORT_BONUS_PERCENT);
    city->exports_this_year += pharaoh_adjust_by_percentage(
        context->prices[resource].sell_price, EXPORT_BONUS_PERCENT);
    return resource;
}

static int32_t next_caravan_resource(int32_t *cursor)
{
    const int32_t value = *cursor;
    *cursor = value + 1;
    if (value + 1 > CARAVAN_RESOURCE_LAST) {
        *cursor = 1;
    }
    return value;
}

static void pay_import(PharaohWarehouseTradeContext *context, int32_t player,
    int32_t building_id, int32_t resource)
{
    PharaohWarehouseCity *city = &context->cities[player];
    PharaohFinanceLedger ledger = {0};
    ledger.treasury = city->treasury;
    ledger.trade_expense_current_year = (uint32_t)city->imports_this_year;
    pharaoh_finance_pay_for_import(&ledger, context->prices, building_id, resource);
    city->treasury = ledger.treasury;
    city->imports_this_year = (int32_t)ledger.trade_expense_current_year;
}

/* 0x0045D370: a caravan sells one load; the backup cursor tests eligibility
   while the primary cursor still chooses the delivered resource. */
int32_t pharaoh_storage_trade_import(PharaohWarehouseTradeContext *context,
    int32_t player, int32_t building_id, int32_t trader)
{
    PharaohWarehouseCity *city = &context->cities[player];
    const uint32_t current = *context->current_player;

    if (!is_yard(&context->buildings[building_id])) {
        return 0;
    }
    for (int32_t attempt = 1; attempt <= CARAVAN_RESOURCE_LAST; ++attempt) {
        if (pharaoh_walker_phrase_trade_can_import(context->trade_rules, (uint32_t)player,
                trader, city->caravan_import_resource) == 0) {
            (void)next_caravan_resource(&city->caravan_import_resource);
            continue;
        }
        {
            const int32_t resource = next_caravan_resource(&city->caravan_import_resource);
            if (pharaoh_city_undo_storage_deliver(context->deliver, current, building_id,
                    resource, LOAD_AMOUNT) == LOAD_AMOUNT) {
                pay_import(context, player, building_id, resource);
                return resource;
            }
        }
        for (int32_t backup = 1; backup <= CARAVAN_RESOURCE_LAST; ++backup) {
            (void)next_caravan_resource(&city->caravan_backup_import_resource);
            if (pharaoh_walker_phrase_trade_can_import(context->trade_rules, (uint32_t)player,
                    trader, city->caravan_backup_import_resource) != 0) {
                const int32_t resource = next_caravan_resource(&city->caravan_import_resource);
                if (pharaoh_city_undo_storage_deliver(context->deliver, current, building_id,
                        resource, LOAD_AMOUNT) == LOAD_AMOUNT) {
                    pay_import(context, player, building_id, resource);
                    return resource;
                }
            }
        }
        return 0;
    }
    return 0;
}
