/* Game calendar: day, month and year tick. */
#include "pharaoh/simulation/day_tick.h"

#include <stddef.h>
#include <string.h>

static uint8_t *player(const PharaohDayTickContext *c)
{
    return c->players + (size_t)*c->current_player * 0x49d8u;
}

static int32_t get32(const uint8_t *p, size_t o)
{
    int32_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static void put32(uint8_t *p, size_t o, int32_t v)
{
    memcpy(p + o, &v, sizeof v);
}

static void run(const PharaohDayTickOperations *o, PharaohDayTickStep first, PharaohDayTickStep last)
{
    for (int32_t s = (int32_t)first; s <= (int32_t)last; ++s) {
        o->step(o->user_data, (PharaohDayTickStep)s);
    }
}

void pharaoh_game_day_tick(const PharaohDayTickContext *c, const PharaohDayTickOperations *o)
{
    uint8_t *p;

    ++*c->total_days;
    if (++*c->day > 0x0f) {
        *c->day = 0;
        p = player(c);
        put32(p, 0x475c, get32(p, 0x273c));
        put32(p, 0x273c, 0);
        put32(p, 0x4760, 0);
        put32(p, 0x4764, 0);
        put32(p, 0x438c, get32(p, 0x438c) + 1);
        run(o, PHARAOH_DAY_STEP_4E81D0, PHARAOH_DAY_STEP_ROADS);
        o->refresh_water(o->user_data, 0, 0, *c->map_width - 1, *c->map_height - 1, 0);
        run(o, PHARAOH_DAY_STEP_517370, PHARAOH_DAY_STEP_4E1640);
        ++*c->month;
        run(o, PHARAOH_DAY_STEP_4E7700, PHARAOH_DAY_STEP_TOMB_MATERIALS);
        if (*c->month <= 0x0b) {
            o->update_ratings(o->user_data, 0);
        } else {
            *c->month = 0;
            *c->autosave_done = 0;
            ++*c->year;
            *c->yearly_counter = 0;
            run(o, PHARAOH_DAY_STEP_4E8630, PHARAOH_DAY_STEP_FIRE_DIRECTION);
            o->update_ratings(o->user_data, 1);
            o->step(o->user_data, PHARAOH_DAY_STEP_4C5300);
        }
        if (*c->month == 0 || *c->month == 6) {
            put32(player(c), 0x471c, 2);
        }
        run(o, PHARAOH_DAY_STEP_4E9700, PHARAOH_DAY_STEP_4EA000);
        if (*c->autosave_done == 0 && *c->autosave_enabled == 1) {
            o->autosave(o->user_data, c->autosave_file);
        }
    }
    if (*c->day == 0 || *c->day == 8) {
        o->step(o->user_data, PHARAOH_DAY_STEP_4E8840);
        if (*c->day == 8) {
            o->step(o->user_data, PHARAOH_DAY_STEP_FLOOD_PREDICTION);
        }
    }
    o->step(o->user_data, PHARAOH_DAY_STEP_4E8DB0);
    p = player(c);
    if (*c->tutorial_a != 0 && get32(p, 0x4720) == 0) {
        put32(p, 0x4720, 1);
        *c->event_popup = 1;
    }
    if (*c->tutorial_b != 0 && get32(p, 0x4724) == 0) {
        put32(p, 0x4724, 1);
        *c->event_popup = 1;
        o->post(o->user_data, 0x13e);
    }
    if (*c->tutorial_c == 0 && get32(player(c), 0x24) >= 0x96) {
        o->tutorial_flag(o->user_data, 1);
    }
}
