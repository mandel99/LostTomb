/* Storage yard supplying a trader's exports. */
#include "pharaoh/commerce/export_yard_search.h"

#include <stddef.h>
#include <string.h>

static const uint8_t *bld(const PharaohExportYardContext *c, int32_t id)
{
    return c->buildings + (size_t)id * 0x108u;
}

static int16_t get16(const uint8_t *p, size_t o)
{
    int16_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static uint8_t *resource_slot(const PharaohExportYardContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u + 0x4494;
}

static int32_t get_resource(const PharaohExportYardContext *c)
{
    int32_t v;
    memcpy(&v, resource_slot(c), sizeof v);
    return v;
}

static void set_resource(const PharaohExportYardContext *c, int32_t v)
{
    memcpy(resource_slot(c), &v, sizeof v);
}

static void advance_resource(const PharaohExportYardContext *c)
{
    const int32_t next = get_resource(c) + 1;
    set_resource(c, next >= 0x24 ? 1 : next);
}

int32_t pharaoh_export_yard_search(const PharaohExportYardContext *c,
    const PharaohExportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network)
{
    int32_t best = 10000, best_id = 0;
    const uint8_t *b;

    advance_resource(c);
    for (int32_t r = 1; r < 0x24; ++r) {
        c->exportable[r] = o->can_export(o->user_data, *c->current_player, trader, r) != 0;
    }
    for (int32_t i = 1; i < 0x24 && c->exportable[get_resource(c)] == 0; ++i) {
        advance_resource(c);
    }
    if (c->exportable[get_resource(c)] == 0) {
        return 0;
    }
    for (int32_t id = 1; id < 4000; ++id) {
        int32_t score = 0x20, part = id;
        b = bld(c, id);
        if (b[0] != 1 || (get16(b, 0x10) != 0x48 && get16(b, 0x10) != 0xc1) || b[0x44] == 0
                || get16(b, 0x20) <= 0 || b[0x14] != network
                || o->storage_amount(o->user_data, id, get_resource(c)) < 100) {
            continue;
        }
        /* Native walks eight +0x3A links and keeps reading record 0 after a zero link. */
        for (int32_t n = 0; n < 8; ++n) {
            part = get16(bld(c, part), 0x3a);
            if (part != 0 && get16(bld(c, part), 0x12) == get_resource(c)
                    && get16(bld(c, part), 0x3c) > 0) {
                --score;
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->user_data, get16(b, 0x06), get16(b, 0x08), x, y, region,
            get16(b, 0x20));
        if (score < best) {
            best = score;
            best_id = id;
        }
    }
    b = bld(c, best_id);
    if (b[0x44] == 1) {
        *c->road_x = get16(b, 0x26);
        *c->road_y = get16(b, 0x28);
        return best_id;
    }
    return o->road_access(o->user_data, get16(b, 0x06), get16(b, 0x08), 3) != 0 ? best_id : 0;
}

static uint8_t *import_slot(const PharaohImportYardContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u + 0x4490;
}

static int32_t import_resource(const PharaohImportYardContext *c)
{
    int32_t v;
    memcpy(&v, import_slot(c), sizeof v);
    return v;
}

static void advance_import(const PharaohImportYardContext *c)
{
    const int32_t next = import_resource(c) + 1;
    const int32_t v = next >= 0x24 ? 1 : next;
    memcpy(import_slot(c), &v, sizeof v);
}

int32_t pharaoh_import_yard_search(const PharaohImportYardContext *c,
    const PharaohImportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network)
{
    int32_t best = 10000, best_id = 0;
    const uint8_t *b;

    advance_import(c);
    for (int32_t r = 1; r < 0x24; ++r) {
        c->importable[r] = o->can_import(o->user_data, *c->current_player, trader, r) != 0;
    }
    for (int32_t i = 1; i < 0x24 && c->importable[import_resource(c)] == 0; ++i) {
        advance_import(c);
    }
    if (c->importable[import_resource(c)] == 0) {
        return 0;
    }
    for (int32_t id = 1; id < 4000; ++id) {
        const int32_t r = import_resource(c);
        int32_t score = 0x20, part = id;
        size_t slot;
        uint8_t policy;
        int16_t limit;
        b = c->buildings + (size_t)id * 0x108u;
        if (b[0] != 1 || (get16(b, 0x10) != 0x48 && get16(b, 0x10) != 0xc1) || b[0x44] == 0
                || get16(b, 0x20) <= 0 || b[0x14] != network || get16(b, 0x40) <= 0) {
            continue;
        }
        slot = (size_t)b[0xc1] * 0xc4u;
        policy = c->storage_policies[slot + (size_t)r];
        if (policy != 0 && policy != 2) {
            continue;
        }
        memcpy(&limit, c->storage_policies + slot + (policy == 0 ? 0x2a : 0x72) + (size_t)r * 2u,
            sizeof limit);
        if (o->storage_amount(o->user_data, id, r) >= limit
                || o->import_capacity(o->user_data, id, r, 400) == 0) {
            continue;
        }
        /* Native walks eight +0x3A links; a zero link reads record 0. */
        for (int32_t n = 0; n < 8; ++n) {
            const uint8_t *p;
            part = get16(c->buildings + (size_t)part * 0x108u, 0x3a);
            p = c->buildings + (size_t)part * 0x108u;
            if (get16(p, 0x12) == 0) {
                score -= 8;
            }
            if (part != 0 && get16(p, 0x12) == import_resource(c) && get16(p, 0x3c) < 400) {
                score -= 4;
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->user_data, get16(b, 0x06), get16(b, 0x08), x, y, region,
            get16(b, 0x20));
        if (score < best) {
            best = score;
            best_id = id;
        }
    }
    b = c->buildings + (size_t)best_id * 0x108u;
    if (b[0x44] == 1) {
        *c->road_x = get16(b, 0x26);
        *c->road_y = get16(b, 0x28);
        return best_id;
    }
    return o->road_access(o->user_data, get16(b, 0x06), get16(b, 0x08), 3) != 0 ? best_id : 0;
}

static int32_t trader_rotation(const PharaohTraderYardContext *c)
{
    int32_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * 0x49d8u + 0x42c4, sizeof v);
    return v;
}

static void advance_trader_rotation(const PharaohTraderYardContext *c)
{
    int32_t v = trader_rotation(c) + 1;
    if (v > 0x23) {
        v = 1;
    }
    memcpy(c->players + (size_t)*c->current_player * 0x49d8u + 0x42c4, &v, sizeof v);
}

int32_t pharaoh_trader_yard_search(const PharaohTraderYardContext *c,
    const PharaohTraderYardOperations *o, int32_t walker, int32_t x, int32_t y, int32_t trader,
    int32_t region)
{
    const uint8_t *w = c->walkers + (size_t)walker * 0x184u;
    int32_t best = 10000, best_id = 0, import_count = 0;
    const uint8_t *b;

    for (int32_t r = 1; r < 0x24; ++r) {
        c->exportable[r] = o->can_export(o->user_data, *c->current_player, trader, r) != 0;
        if (w[0x6f] > 7) {
            c->exportable[r] = 0;
        }
        c->importable[r] = trader != 0
            && o->can_import(o->user_data, *c->current_player, trader, r) != 0;
        if (get16(w, 0x74) > 7) {
            c->importable[r] = 0;
        }
    }
    for (int32_t r = 1; r < 0x24; ++r) {
        if (c->importable[r] == 1) {
            ++import_count;
        }
    }
    for (int32_t id = 1; id < 4000; ++id) {
        size_t slot;
        int32_t wanted = 0, score = 0x20, part = id;
        b = c->buildings + (size_t)id * 0x108u;
        if (b[0] != 1 || (get16(b, 0x10) != 0x48 && get16(b, 0x10) != 0xc1) || b[0x44] == 0
                || get16(b, 0x20) <= 0 || get16(b, 0x40) == 0) {
            continue;
        }
        slot = (size_t)b[0xc1] * 0xc4u;
        if (o->yard_can_import(o->user_data, walker, w[0x0f], id, w[0x6e]) == 0
                && o->yard_can_export(o->user_data, walker, w[0x0f], id, w[0x6e]) == 0) {
            continue;
        }
        for (int32_t r = 1; r < 0x24; ++r) {
            const uint8_t policy = c->storage_policies[slot + (size_t)r];
            if (policy != 1 && policy != 3
                    && o->can_import(o->user_data, *c->current_player, trader, r) != 0) {
                ++wanted;
            }
        }
        for (int32_t n = 0; n < 8; ++n) {
            const uint8_t *p;
            part = get16(c->buildings + (size_t)part * 0x108u, 0x3a);
            p = c->buildings + (size_t)part * 0x108u;
            if (part != 0 && c->exportable[get16(p, 0x12)] != 0) {
                score -= 4;
            }
            if (import_count != 0 && wanted != 0 && c->storage_slot_flags[slot] == 0) {
                for (int32_t tries = 1;;) {
                    advance_trader_rotation(c);
                    if (c->storage_policies[slot + (size_t)trader_rotation(c)] != 1 || ++tries >= 0x24) {
                        break;
                    }
                }
                if (c->storage_policies[slot + (size_t)trader_rotation(c)] != 1) {
                    const int16_t held = get16(p, 0x12);
                    if (held == 0) {
                        score -= 0x10;
                    }
                    if (part != 0 && c->importable[held] != 0 && get16(p, 0x3c) < 400
                            && held == trader_rotation(c)) {
                        score -= 8;
                    }
                }
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->user_data, get16(b, 0x06), get16(b, 0x08), x, y, region,
            get16(b, 0x20));
        if (score < best) {
            best = score;
            best_id = id;
        }
    }
    b = c->buildings + (size_t)best_id * 0x108u;
    if (b[0x44] == 1) {
        *c->road_x = get16(b, 0x26);
        *c->road_y = get16(b, 0x28);
        return best_id;
    }
    return o->road_access(o->user_data, get16(b, 0x06), get16(b, 0x08), 3) != 0 ? best_id : 0;
}
