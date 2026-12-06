/* Water lift propagation and well service refresh. */
#include "pharaoh/map/water_lift_propagation.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/memory_fill.h"

static uint8_t *bld(const PharaohWaterLiftContext *c, int32_t id)
{
    return c->buildings + (size_t)id * 0x108u;
}

static int16_t get16(const uint8_t *p, size_t o)
{
    int16_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static int32_t get32(const uint8_t *p, size_t o)
{
    int32_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

void pharaoh_water_lift_propagation_rebuild(const PharaohWaterLiftContext *c,
    const PharaohWaterLiftOperations *o)
{
    int32_t limit;
    uint8_t changed;

    pharaoh_memory_and_u32(c->terrain, 0xcb10u, 0xfeffdfffu);
    o->reset_water_tiles(o->user_data);
    pharaoh_memory_fill_bytes((uint32_t *)(void *)c->work_list, 8000u, 0);
    *c->work_cursor = 0;
    *c->work_count = 0;
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        uint8_t *b = bld(c, id);
        uint8_t before;
        if (b[0] != 1 || get16(b, 0x10) != 0x5a) {
            continue;
        }
        c->work_list[(*c->work_count)++] = (int16_t)id;
        before = b[0x35];
        b[0x35] = *c->lifts_disabled == 0 && o->lift_has_source(o->user_data, id) != 0 ? 2 : 0;
        if (b[0x35] != before) {
            o->lift_state_changed(o->user_data, id);
        }
    }
    o->refresh_floods(o->user_data);
    limit = *c->work_count;
    do {
        changed = 0;
        *c->work_cursor = 0;
        if (limit < 1) {
            break;
        }
        do {
            const int32_t id = c->work_list[(*c->work_cursor)++];
            uint8_t *b = bld(c, id);
            if (b[0x35] == 2 && get16(b, 0x40) > 0) {
                b[0x35] = 1;
                changed = 1;
                (void)o->water_orientation(o->user_data, get16(b, 0x06), get16(b, 0x08), 0, 1);
                *c->lift_orientation = b[0xaa];
                o->irrigate_from(o->user_data,
                    get32(b, 0x0c) + c->front_offsets[*c->lift_orientation ^ 2]);
                o->irrigate_from(o->user_data,
                    get32(b, 0x0c) + c->back_offsets[*c->lift_orientation ^ 2]);
                limit = *c->work_count;
            }
        } while (*c->work_cursor < limit);
    } while (changed);
    *c->work_cursor = 0;
    for (int32_t index = 0; index < limit; index = *c->work_cursor) {
        uint8_t *b;
        *c->work_cursor = index + 1;
        b = bld(c, c->work_list[index]);
        if (get16(b, 0x40) > 0 && b[0x35] != 0) {
            o->mark_terrain(o->user_data, get16(b, 0x06), get16(b, 0x08), 2, 2, 0x1000000u);
            limit = *c->work_count;
        }
    }
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        uint8_t *b = bld(c, id);
        const int16_t type = get16(b, 0x10);
        int32_t image;
        if (b[0] != 1 || (type != 0x5c && type != 0xb4)) {
            continue;
        }
        image = type == 0x5c ? *c->well_image : *c->fountain_image;
        if (c->desirability[get32(b, 0x0c)] >= 30) {
            image += 2;
        }
        if (type == 0x5c) {
            o->set_building_image(o->user_data, (uint16_t)id, get16(b, 0x06), get16(b, 0x08), 1, 1, image, 8);
            o->mark_terrain(o->user_data, get16(b, 0x06), get16(b, 0x08), 1, 2, 0x2000u);
        } else {
            o->set_building_image(o->user_data, (uint16_t)id, get16(b, 0x06), get16(b, 0x08), 2, 2, image, 8);
        }
        b[0x35] = 1;
    }
}
