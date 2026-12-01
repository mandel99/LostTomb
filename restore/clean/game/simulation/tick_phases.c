/* City simulation tick phase dispatcher. */
#include "pharaoh/simulation/tick_phases.h"

#include <stddef.h>
#include <string.h>

static uint8_t *player(const PharaohTickPhaseContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u;
}

static int32_t get32(const uint8_t *p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; }
static void put32(uint8_t *p, size_t o, int32_t v) { memcpy(p + o, &v, 4); }

static void step(const PharaohTickPhaseOperations *o, PharaohTickStep s)
{
    o->step(o->user_data, s);
}

static void run_phase(const PharaohTickPhaseContext *c, const PharaohTickPhaseOperations *o)
{
    uint8_t *p;

    switch (*c->tick) {
    case 1: o->gods_mood(o->user_data, 1); break;
    case 2: step(o, PHARAOH_TICK_EXPORT_KEEP); break;
    case 3: *c->phase_flag = 1; break;
    case 4: step(o, PHARAOH_TICK_DEBT_BAILOUT); break;
    case 5: o->armies(o->user_data, 0); break;
    case 7: step(o, PHARAOH_TICK_ROAD_NETWORKS); break;
    case 8: step(o, PHARAOH_TICK_GRANARY_SUPPLY); break;
    case 9: step(o, PHARAOH_TICK_FLAG_RESET); break;
    case 10: step(o, PHARAOH_TICK_HIGHEST_IDS); break;
    case 11:
        p = player(c);
        put32(p, 0x24, 0);
        for (int32_t i = 0; i < 100; ++i) {
            int16_t v;
            memcpy(&v, p + 0x25c4 + (size_t)i * 2u, 2);
            put32(p, 0x24, get32(p, 0x24) + v);
        }
        if (get32(p, 0x469c) < get32(p, 0x24)) {
            put32(p, 0x469c, get32(p, 0x24));
        }
        break;
    case 12: step(o, PHARAOH_TICK_HOUSES_COVERED); break;
    case 16: step(o, PHARAOH_TICK_WAREHOUSE_STOCK); break;
    case 17: step(o, PHARAOH_TICK_FOOD); break;
    case 18: step(o, PHARAOH_TICK_WORKSHOP_STOCK); break;
    case 19: step(o, PHARAOH_TICK_DOCK_WATER); break;
    case 20: step(o, PHARAOH_TICK_PRODUCTION); step(o, PHARAOH_TICK_VEGETATION); break;
    case 21: step(o, PHARAOH_TICK_KINGDOM_ACCESS); break;
    case 22: step(o, PHARAOH_TICK_HOUSING_CAPACITY); break;
    case 23: step(o, PHARAOH_TICK_MIGRATION); break;
    case 24: step(o, PHARAOH_TICK_OVERCROWDING); break;
    case 25:
        step(o, PHARAOH_TICK_LABOR_DEMAND);
        step(o, PHARAOH_TICK_UNEMPLOYMENT);
        step(o, PHARAOH_TICK_LABOR_SHARES);
        step(o, PHARAOH_TICK_LABOR_ASSIGN);
        break;
    case 27: step(o, PHARAOH_TICK_WATER_LIFTS); break;
    case 28: step(o, PHARAOH_TICK_WATER_ACCESS); break;
    case 29: o->armies(o->user_data, 1); break;
    case 30: *c->phase_flag = 1; break;
    case 31: step(o, PHARAOH_TICK_WALKER_GENERATION); break;
    case 32: step(o, PHARAOH_TICK_TRADERS); step(o, PHARAOH_TICK_MONUMENTS); break;
    case 33: step(o, PHARAOH_TICK_BUILDING_COUNTS); step(o, PHARAOH_TICK_SERVICE_COVERAGE); break;
    case 34: step(o, PHARAOH_TICK_MONEY_VALUES); break;
    case 35: {
        int16_t festival;
        p = player(c);
        memcpy(&festival, p + 0x4478, 2);
        if (festival == 0 || o->building_group(o->user_data, get32(p, 0x472c)) != 4) {
            step(o, PHARAOH_TICK_CULTURE_DECAY);
        } else if (get32(player(c), 0x4990) == 0) {
            step(o, PHARAOH_TICK_CULTURE_DECAY);
            put32(player(c), 0x4990, 10);
        } else {
            put32(player(c), 0x4990, 0);
        }
        break;
    }
    case 36: step(o, PHARAOH_TICK_HOUSE_CULTURE); break;
    case 37: step(o, PHARAOH_TICK_DESIRABILITY_BUILDINGS); step(o, PHARAOH_TICK_DESIRABILITY_TERRAIN); break;
    case 38: step(o, PHARAOH_TICK_BUILDING_DESIRABILITY); break;
    case 39: step(o, PHARAOH_TICK_HOUSE_EVOLVE); break;
    case 40: step(o, PHARAOH_TICK_LIFECYCLE); break;
    case 43: step(o, PHARAOH_TICK_BURNING_RUINS); break;
    case 44: step(o, PHARAOH_TICK_FIRE_DAMAGE); break;
    case 45: step(o, PHARAOH_TICK_CRIMINALS); step(o, PHARAOH_TICK_SERVICE_DECAY); break;
    case 47: step(o, PHARAOH_TICK_RESET_COUNTERS); break;
    case 48: step(o, PHARAOH_TICK_TAX_COLLECTOR_DECAY); break;
    case 49: step(o, PHARAOH_TICK_ENTERTAINMENT); break;
    default: break;
    }
}

static int count_down(int32_t *value)
{
    return *value > 0 && --*value == 0;
}

void pharaoh_city_tick_phase(const PharaohTickPhaseContext *c, const PharaohTickPhaseOperations *o)
{
    run_phase(c, o);
    for (int32_t i = 0; i < 3; ++i) {
        if (i == 2 && *c->last_warning != 1) {
            break;
        }
        if (count_down(c->sound_countdowns[i])) {
            o->close_sound(o->user_data, 2);
            *c->sound_playing = 0;
        }
    }
    if (*c->sweep_countdown > 0) {
        if (--*c->sweep_countdown == 0) {
            o->refresh_water(o->user_data, 0, 0, *c->map_height - 1, *c->map_width - 1, 1);
            o->refresh_marshland(o->user_data, 0, 0, *c->map_height - 1, *c->map_width - 1);
            step(o, PHARAOH_TICK_ROTATED_IMAGES);
            for (int32_t w = 1; w < 2000; ++w) {
                const uint8_t *r = c->walkers + (size_t)w * 0x184u;
                if (r[0x0e] != 0 && r[0x0a] == 0x5f) {
                    o->attach_walker(o->user_data, w);
                }
            }
        } else {
            const int32_t column = (*c->sweep_total - *c->sweep_countdown) / 2;
            if (column < 0xe4) {
                o->refresh_water(o->user_data, 0xe5 - column, 0, 0xe6 - column, *c->map_height - 1, 1);
                o->refresh_marshland(o->user_data, 0xe5 - column, 0, 0xe6 - column, *c->map_height - 1);
                step(o, PHARAOH_TICK_ROTATED_IMAGES);
            }
        }
        *c->redraw = 1;
    }
    if (count_down(c->pyramid_countdown)) {
        *c->pyramid_active = 0;
    }
    if (++*c->tick > 0x32) {
        *c->tick = 0;
        step(o, PHARAOH_TICK_DAY);
    }
    if (*c->pyramid_active != 0) {
        step(o, PHARAOH_TICK_PYRAMIDS);
    }
}
