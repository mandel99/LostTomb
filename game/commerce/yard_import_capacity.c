/* Storage yard import capacity. */
#include "pharaoh/commerce/yard_import_capacity.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/commerce/storage_queries.h"

static const uint8_t *player(const PharaohYardImportContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u;
}

static int32_t dword_at(const uint8_t *p, size_t offset)
{
    int32_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

static int16_t word_at(const uint8_t *p, size_t offset)
{
    int16_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

int32_t pharaoh_yard_import_capacity(const PharaohYardImportContext *c, int32_t yard,
    int32_t resource, int32_t amount)
{
    const int16_t type = c->buildings[yard].building_type;
    int32_t stored = 0, part = yard, room;

    if (type != 0x48 && type != 0xc1) {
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
    if (word_at(player(c), 0x2826 + (size_t)resource * 2u) == 1) {
        const int32_t traded = dword_at(player(c), 0x48f0 + (size_t)resource * 4u);
        const int32_t quota = word_at(player(c), 0x286e + (size_t)resource * 2u) * 100;
        if (quota <= traded + amount * 100) {
            return traded < quota ? (quota - traded) / 100 : 0;
        }
    } else {
        const int32_t limit = c->import_limits[resource];
        const int32_t traded = dword_at(player(c), 0x48f0 + (size_t)resource * 4u);
        if (limit <= traded + amount * 100) {
            if (limit <= traded) {
                return 0;
            }
            amount = (limit - traded) / 100;
        }
    }
    return amount;
}
