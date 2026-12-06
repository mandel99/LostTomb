/* Industry production progress. */
#include "pharaoh/building/industry_production.h"

#include <stddef.h>
#include <string.h>

static int16_t get16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }
static void put16(uint8_t *p, size_t o, int32_t v) { const int16_t w = (int16_t)v; memcpy(p + o, &w, 2); }

static int festival_group2(const PharaohIndustryProductionContext *c,
    const PharaohIndustryProductionOperations *o, int32_t *god)
{
    const uint8_t *p = c->players + (size_t)*c->current_player * 0x49d8u;
    int16_t festival;
    memcpy(&festival, p + 0x4478, 2);
    memcpy(god, p + 0x472c, 4);
    return festival != 0 && o->god_group(o->user_data, *god) == 2;
}

void pharaoh_industry_production_update(const PharaohIndustryProductionContext *c,
    const PharaohIndustryProductionOperations *o)
{
    o->prepare_farms(o->user_data);
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        uint8_t *b = c->buildings + (size_t)id * 0x108u;
        const int16_t type = get16(b, 0x10);
        int32_t god;

        if (b[0] != 1 || b[0x43] == 0) {
            if (type == 0xb1 && b[0] != 0 && get16(b, 0x40) > 0
                    && (get16(b, 0x12) == 0 || get16(b, 0x3c) > 0)) {
                put16(b, 0x54, get16(b, 0x54) + get16(b, 0x40));
                if (get16(b, 0x54) > 400) {
                    put16(b, 0x54, 400);
                }
            }
            continue;
        }
        if (o->is_floodplain_farm(o->user_data, id) != 0) {
            if (b[0xa6] != 0 && o->resource_blocked(o->user_data, id) == 0) {
                put16(b, 0x40, get16(c->model_workers + (size_t)type * 0x28u, 0));
            } else {
                put16(b, 0x40, 0);
            }
        }
        if (get16(b, 0x18) < 1 && o->is_floodplain_farm(o->user_data, id) == 0) {
            continue;
        }
        if (get16(b, 0x40) <= 0 || (get16(b, 0x12) != 0 && get16(b, 0x3c) < 100)) {
            continue;
        }
        if (get16(b, 0xce) != 0 && get16(b, 0xcc) < (type != 0xcc ? 100 : 25)) {
            continue;
        }
        if (b[0xad] != 0) {
            --b[0xad];
            continue;
        }
        if (b[0xa9] != 0) {
            --b[0xa9];
        }
        if (o->production_paused(o->user_data, id) == 0) {
            put16(b, 0x54, get16(b, 0x54) + get16(b, 0x40));
        }
        switch (type) {
        case 0x4a: case 0x6d: case 0x6f: case 0x71: case 0xa1: case 0xa2: case 0xd9:
            if (festival_group2(c, o, &god)) {
                put16(b, 0x54, get16(b, 0x54) + get16(b, 0x40) / 2);
            }
            break;
        case 0x6a: case 0x6b: case 0xb1: case 0xb2: case 0xb3: case 0xcc: case 0xd8: case 0xdd:
        case 0xe7:
            if (festival_group2(c, o, &god) && o->temple_upgrade_present(o->user_data, god, 1) != 0) {
                put16(b, 0x54, get16(b, 0x54) + get16(b, 0x40) / 2);
            }
            break;
        default:
            break;
        }
        if (o->is_farm(o->user_data, id) == 0) {
            const int32_t limit = get16(b, 0x12) != 0 ? 400 : 200;
            if (get16(b, 0x54) > limit) {
                put16(b, 0x54, limit);
            }
        }
    }
}
