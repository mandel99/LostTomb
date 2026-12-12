/* Storage yard import capacity. */
#include "pharaoh/commerce/yard_import_capacity.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_type_ids.h"

static const PharaohScenarioPlayerRuntime *player(const PharaohYardImportContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

int32_t pharaoh_yard_import_capacity(const PharaohYardImportContext *c, int32_t yard,
    int32_t resource, int32_t amount)
{
    const int16_t type = c->buildings[yard].building_type;
    int32_t stored = 0, part = yard, room;

    if (type != BuildingStorageYard && type != BuildingStorageYardUp) {
        return 0;
    }
    (void)pharaoh_storageyard_resource_amount(c->buildings, yard, resource);
    if (pharaoh_city_undo_storage_limit_exceeded(c->buildings, c->storages, yard, 0, resource) != 0 ||
            pharaoh_city_undo_storage_limit_exceeded(c->buildings, c->storages, yard, amount,
                resource) != 0) {
        return 0;
    }
    for (int32_t i = 0; i < 8; ++i) {
        part = c->buildings[part].next_part_building_id;
        if (c->buildings[part].storage_link_amount > 0) {
            stored += c->buildings[part].storage_link_amount;
        }
    }
    room = 0xc80 - stored;
    if (room <= amount) {
        amount = room;
        if (room < 100) {
            return 0;
        }
    }
    amount /= 100;
    if (player(c)->trade_status[resource] == 1) {
        const int32_t traded = (int32_t)player(c)->resources_stored[resource];
        const int32_t quota = player(c)->trade_amount_hundreds[resource] * 100;
        if (quota <= traded + amount * 100) {
            return traded < quota ? (quota - traded) / 100 : 0;
        }
    } else {
        const int32_t limit = c->import_limits[resource];
        const int32_t traded = (int32_t)player(c)->resources_stored[resource];
        if (limit <= traded + amount * 100) {
            if (limit <= traded) {
                return 0;
            }
            amount = (limit - traded) / 100;
        }
    }
    return amount;
}
