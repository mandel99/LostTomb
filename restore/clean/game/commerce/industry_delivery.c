/* Raw material deliveries to workshops and monuments. */
#include "pharaoh/commerce/industry_delivery.h"

#include "pharaoh/core/percentage_scale.h"

#include <stddef.h>
#include <string.h>

static int16_t get16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }
static void add16(uint8_t *p, size_t o) { const int16_t v = (int16_t)(get16(p, o) + 1); memcpy(p + o, &v, 2); }

int32_t pharaoh_industry_material_type(int32_t resource)
{
    static const int8_t types[35] = {
        -1, -1, 21, -1, -1, -1, -1, -1, 22, 13, 8, 5, 7, 24, 9, 19, 1, 16, 10, -1,
        4, 15, 11, 12, 3, 6, -1, -1, 14, 17, 18, 23, 20, 25, 26
    };
    return (uint32_t)resource < 35u ? types[resource] : -1;
}

int32_t pharaoh_industry_material_resource(int32_t type)
{
    static const int8_t resources[27] = {
        -1, 16, -1, 24, 20, 11, 25, 12, 10, 14, 18, 22, 23, 9, 28, 21, 17, 29, 30, -1,
        32, 2, 8, 31, 13, 33, 34
    };
    return (uint32_t)type < 27u ? resources[type] : -1;
}

int32_t pharaoh_industry_capacity(int32_t building_type)
{
    switch (building_type) {
    case 0x20: case 0x33: return 300;
    case 0x2f: case 0x35: return 500;
    case 0x54: case 0x55: case 0x56: case 0x57: case 0xb8: case 0xbb: case 0xbc: case 0xbd:
        return 100000;
    default: return 200;
    }
}

int pharaoh_industry_accepts_goods(int32_t building_type)
{
    if (building_type >= 0x6e && building_type <= 0x72) {
        return 1;
    }
    switch (building_type) {
    case 0x20: case 0x2f: case 0x33: case 0x35: case 0x4a: case 0xb1: case 0xb2: case 0xbb:
    case 0xbc: case 0xbd: case 0xc2: case 0xcb: case 0xcc: case 0xcd: case 0xe2: case 0xe7:
    case 0xe8: case 0xe9:
        return 1;
    default:
        return 0;
    }
}

static int32_t player_stop(const PharaohIndustryDeliveryContext *c, int32_t resource)
{
    int32_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * 0x49d8u + 0x2a88 + (size_t)resource * 4u,
        sizeof v);
    return v;
}

int32_t pharaoh_industry_delivery_destination(const PharaohIndustryDeliveryContext *c,
    const PharaohIndustryDeliveryOperations *o, uint32_t walker, int32_t resource,
    uint32_t network)
{
    int32_t best_stock = 10000, best_pending = 10000, index, selected, type;
    uint8_t *b;

    if (player_stop(c, resource) != 0) {
        return 0;
    }
    type = pharaoh_industry_material_type(resource);
    if (type < 0) {
        return 0;
    }
    *c->candidate_count = 0;
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        int32_t kind, stock, pending, limit;
        b = c->buildings + (size_t)id * 0x108u;
        if (b[0] != 1 || o->resource_blocked(o->user_data, id) != 0) {
            continue;
        }
        kind = get16(b, 0x10);
        if (!pharaoh_industry_accepts_goods(kind) || b[0x44] == 0 || get16(b, 0x20) <= 0
                || (get16(b, 0x12) != type && get16(b, 0xce) != type) || b[0x14] != network) {
            continue;
        }
        if ((kind == 0xbb || kind == 0xbc || kind == 0xbd) && get16(b, 0x40) == 0) {
            continue;
        }
        if (get16(b, 0xce) != 0 && get16(b, 0xce) == type) {
            stock = get16(b, 0xcc);
            pending = get16(b, 0x106);
        } else {
            stock = get16(b, 0x3c);
            pending = get16(b, 0x104);
        }
        limit = pharaoh_industry_capacity(kind);
        if (stock + 100 > limit || (pending > 0 && limit - pending * 100 - stock <= 0)) {
            continue;
        }
        if (pending > best_pending || stock > best_stock) {
            continue;
        }
        if (stock < best_stock) {
            *c->candidate_count = 0;
            best_stock = stock;
            best_pending = pending;
        }
        c->candidate_buildings[*c->candidate_count] = id;
        c->candidate_tiles[*c->candidate_count] = *c->map_grid_start + get16(b, 0x26) + get16(b, 0x28) * 0xe4;
        ++*c->candidate_count;
    }
    index = o->nearest(o->user_data, walker, c->candidate_tiles, *c->candidate_count);
    selected = index != 0 ? c->candidate_buildings[index - 1] : 0;
    b = c->buildings + (size_t)selected * 0x108u;
    *c->road_x = get16(b, 0x26);
    *c->road_y = get16(b, 0x28);
    if (selected != 0) {
        if (get16(b, 0x10) == 0xcc && resource == pharaoh_industry_material_resource(get16(b, 0xce))) {
            add16(b, 0x106);
        } else {
            add16(b, 0x104);
        }
    }
    return selected;
}

int32_t pharaoh_industry_monument_destination(const PharaohIndustryDeliveryContext *c,
    const PharaohIndustryDeliveryOperations *o, uint32_t unused_walker, uint32_t unused,
    int32_t resource, uint32_t network)
{
    int32_t selected, stock, pending, type;
    uint8_t *b;

    (void)unused_walker;
    (void)unused;
    memcpy(&selected, c->players + (size_t)*c->current_player * 0x49d8u + 0x44ac, sizeof selected);
    b = c->buildings + (size_t)selected * 0x108u;
    type = pharaoh_industry_material_type(resource);
    if (resource != 10 && resource != 28) {
        return 0;
    }
    if (player_stop(c, resource) != 0 || *c->workshop_count <= 0) {
        return 0;
    }
    if (get16(b, 0x12) == type) {
        stock = get16(b, 0x3c);
        if (stock >= pharaoh_industry_capacity(get16(b, 0x10))) {
            return 0;
        }
        pending = get16(b, 0x104);
        if (pending > 0 && pharaoh_industry_capacity(get16(b, 0x10)) - pending * 100 - stock <= 0) {
            return 0;
        }
    }
    if (get16(b, 0xce) == type) {
        stock = get16(b, 0xcc);
        if (stock >= pharaoh_industry_capacity(get16(b, 0x10))) {
            return 0;
        }
        pending = get16(b, 0x106);
        if (pending > 0 && pharaoh_industry_capacity(get16(b, 0x10)) - pending * 100 - stock <= 0) {
            return 0;
        }
    }
    if (*c->monument_sites <= 0
            || o->road_access(o->user_data, get16(b, 0x06), get16(b, 0x08), b[3]) == 0
            || b[0x14] != network) {
        return 0;
    }
    if (get16(b, 0x12) == type) {
        add16(b, 0x104);
    }
    if (get16(b, 0xce) == type) {
        add16(b, 0x106);
    }
    return selected;
}

static const uint8_t *yard_bld(const PharaohYardDispatchContext *c, int32_t id)
{
    return c->buildings + (size_t)id * 0x108u;
}

static int32_t yard_stop(const PharaohYardDispatchContext *c, int32_t resource)
{
    int32_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * 0x49d8u + 0x2a88 + (size_t)resource * 4u,
        sizeof v);
    return v;
}

/* First of the yard's eight +0x3A parts holding `resource` without a stop. */
static int part_holds(const PharaohYardDispatchContext *c, int32_t yard, int32_t resource)
{
    int32_t part = yard;
    for (int32_t i = 0; i < 8; ++i) {
        const uint8_t *p;
        part = get16(yard_bld(c, part), 0x3a);
        p = yard_bld(c, part);
        if (part > 0 && get16(p, 0x3c) > 0 && yard_stop(c, get16(p, 0x12)) == 0
                && get16(p, 0x12) == resource) {
            return 1;
        }
    }
    return 0;
}

int32_t pharaoh_storage_yard_dispatch(const PharaohYardDispatchContext *c,
    const PharaohYardDispatchOperations *o, int32_t yard, int32_t gather)
{
    const uint8_t *y = yard_bld(c, yard);
    const size_t slot = (size_t)y[0xc1] * 0xc4u;
    const uint8_t network = c->road_networks[get16(y, 0x28) * 0xe4 + *c->map_grid_start + get16(y, 0x26)];
    int32_t part;

    if (pharaoh_scale_value_to_percent(get16(y, 0x40),
            c->model_workers[(size_t)get16(y, 0x10) * 10u]).value < 0x32) {
        return -1;
    }
    if (gather != 0) {
        for (int32_t r = 1; r < 0x24; ++r) {
            int16_t limit;
            if (c->storage_policies[slot + (size_t)r] != 2 || yard_stop(c, r) != 0) {
                continue;
            }
            memcpy(&limit, c->storage_policies + slot + 0x72 + (size_t)r * 2u, sizeof limit);
            if (o->storage_amount(o->user_data, yard, r) <= limit) {
                *c->gather_resource = r;
                return 0;
            }
        }
    }
    if (*c->workshop_count > 0 && *c->monument_sites != 0) {
        int32_t site;
        const uint8_t *m;
        memcpy(&site, c->players + (size_t)*c->current_player * 0x49d8u + 0x44ac, sizeof site);
        m = yard_bld(c, site);
        if (y[0x14] == m[0x14]) {
            const int16_t first = get16(m, 0x3c), second = get16(m, 0xcc);
            const int32_t cap = pharaoh_industry_capacity(get16(m, 0x10));
            if (second < first) {
                if (second + get16(m, 0x106) * 100 < cap && part_holds(c, yard, 0x1c)) {
                    return 0x1c;
                }
                if (first + get16(m, 0x104) * 100 < cap && part_holds(c, yard, 10)) {
                    return 10;
                }
            } else {
                if (first + get16(m, 0x104) * 100 < cap && part_holds(c, yard, 10)) {
                    return 10;
                }
                if (second + get16(m, 0x106) * 100 < cap && part_holds(c, yard, 0x1c)) {
                    return 0x1c;
                }
            }
        }
    }
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        const uint8_t *b = yard_bld(c, id);
        const int16_t kind = get16(b, 0x10);
        const int32_t cap = pharaoh_industry_capacity(kind);
        if (b[0] == 0 || get16(b, 0x40) == 0 || !pharaoh_industry_accepts_goods(kind)
                || o->resource_blocked(o->user_data, id) != 0) {
            continue;
        }
        part = yard;
        for (int32_t i = 0; i < 8; ++i) {
            const uint8_t *p;
            int32_t resource, type, demand;
            part = get16(yard_bld(c, part), 0x3a);
            p = yard_bld(c, part);
            if (part <= 0 || get16(p, 0x3c) <= 0 || b[0x14] != network) {
                continue;
            }
            resource = get16(p, 0x12);
            if (yard_stop(c, resource) != 0) {
                continue;
            }
            type = pharaoh_industry_material_type(resource);
            if (type < 0) {
                continue;
            }
            memcpy(&demand, c->players + (size_t)*c->current_player * 0x49d8u + 0x3d04
                + (size_t)type * 4u, sizeof demand);
            if (demand <= 0) {
                continue;
            }
            if (get16(b, 0x12) == type) {
                if (get16(b, 0x3c) < cap && get16(b, 0x3c) + 100 <= cap) {
                    return resource;
                }
            } else if (get16(b, 0xce) != 0 && get16(b, 0xce) == type) {
                if (get16(b, 0xcc) < cap && get16(b, 0xcc) + 100 <= cap) {
                    return resource;
                }
            }
        }
    }
    part = yard;
    for (int32_t i = 0;; ++i) {
        const uint8_t *p;
        part = get16(yard_bld(c, part), 0x3a);
        p = yard_bld(c, part);
        if (part >= 1 && get16(p, 0x3c) >= 1 && c->storage_policies[slot + (size_t)get16(p, 0x12)] == 3) {
            return get16(p, 0x12);
        }
        if (i >= 7) {
            return -1;
        }
    }
}
