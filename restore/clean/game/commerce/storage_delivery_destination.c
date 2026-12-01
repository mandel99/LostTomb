/* Storage yard destination for cart pushers. */
#include "pharaoh/commerce/storage_delivery_destination.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_scale.h"

static const uint8_t *bld(const PharaohStorageDestinationContext *c, int32_t id)
{
    return c->buildings + (size_t)id * 0x108u;
}

static int16_t get16(const uint8_t *p, size_t o)
{
    int16_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static int accepts(const PharaohStorageDestinationContext *c,
    const PharaohStorageDestinationOperations *o, int32_t source, int32_t id, int32_t resource)
{
    const uint8_t *b = bld(c, id);
    const int32_t root = o->follow_link(o->user_data, id);
    const uint8_t *r = bld(c, root);
    const size_t slot = (size_t)r[0xc1] * 0xc4u;
    const uint8_t policy = c->storage_policies[slot + (size_t)resource];
    int16_t limit;

    if (source == root && policy != 2) {
        return 0;
    }
    if (policy != 0 && policy != 2) {
        return 0;
    }
    memcpy(&limit, c->storage_policies + slot + (policy == 0 ? 0x2a : 0x72) + (size_t)resource * 2u,
        sizeof limit);
    if (o->storage_amount(o->user_data, root, resource) >= limit) {
        return 0;
    }
    if (pharaoh_scale_value_to_percent(get16(r, 0x40),
            c->model_workers[(size_t)get16(r, 0x10) * 10u]).value < 100) {
        ++*c->understaffed;
        return 0;
    }
    if (get16(b, 0x12) != 0 && (get16(b, 0x12) != resource || get16(b, 0x3c) >= 400)) {
        return 0;
    }
    return 1;
}

int32_t pharaoh_storage_delivery_destination(const PharaohStorageDestinationContext *c,
    const PharaohStorageDestinationOperations *o, int32_t source, uint32_t walker,
    int32_t resource, uint32_t network)
{
    int32_t index, selected, root;
    const uint8_t *r;

    *c->candidate_count = 0;
    if (resource == 0x15) {
        return 0;
    }
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        const uint8_t *b = bld(c, id);
        if (b[0] != 1 || get16(b, 0x10) != 0x49 || b[0x44] == 0 || get16(b, 0x20) <= 0
                || b[0x14] != network || !accepts(c, o, source, id, resource)) {
            continue;
        }
        root = o->follow_link(o->user_data, id);
        r = bld(c, root);
        if (r[0x44] == 1) {
            c->candidate_buildings[*c->candidate_count] = id;
            c->candidate_tiles[*c->candidate_count] = *c->map_grid_start + get16(r, 0x26)
                + get16(r, 0x28) * 0xe4;
            ++*c->candidate_count;
        } else if (o->road_access(o->user_data, get16(r, 0x06), get16(r, 0x08), 3) != 0) {
            c->candidate_buildings[*c->candidate_count] = id;
            c->candidate_tiles[*c->candidate_count] = *c->road_x + *c->road_y * 0xe4
                + *c->map_grid_start;
            ++*c->candidate_count;
        }
    }
    if (*c->candidate_count == 0) {
        return 0;
    }
    index = o->nearest(o->user_data, walker, c->candidate_tiles, *c->candidate_count);
    if (index == 0) {
        return 0;
    }
    selected = c->candidate_buildings[index - 1];
    root = o->follow_link(o->user_data, selected);
    r = bld(c, root);
    *c->road_x = get16(r, 0x26);
    *c->road_y = get16(r, 0x28);
    if (r[0x44] == 1 || o->road_access(o->user_data, get16(r, 0x06), get16(r, 0x08), 3) != 0) {
        return selected;
    }
    return 0;
}
