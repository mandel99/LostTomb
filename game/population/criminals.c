/* House criminal and tomb robber spawning (Pharaoh.exe 0x00469B90..0x00469E40). */
#include "pharaoh/population/criminals.h"

#include "pharaoh/core/native_field_view.h"
#include "pharaoh/core/x87_numeric.h"

enum {
    B_STATE = 0x00, B_OWNER = 0x01, B_SIZE = 0x03, B_HOUSE_SIZE = 0x05, B_X = 0x06, B_Y = 0x08,
    B_TYPE = 0x10, B_SUBTYPE = 0x12, B_LINK = 0x16, B_HOUSE_POP = 0x1c, B_CRIMINAL = 0x2a,
    B_RANDOM = 0x4d, B_CRIME = 0xe4,
    W_STATE = 0x0e, W_TYPE = 0x0a, W_WAIT = 0x36, W_ACTION = 0x38, W_HOME = 0x5a,
    HOUSE_MODEL_STRIDE = 88, HOUSE_CRIME = 0x14, PLAYER_STRIDE = 0x49d8, PLAYER_POPULATION = 0x24,
    THIEF = 0x17, ROBBER = 0x18
};

static uint8_t *building(PharaohCriminalContext *c, int32_t id)
{
    return pharaoh_nv_rec(c->buildings, PHARAOH_NV_BUILDING_STRIDE, id);
}

static uint8_t *walker(PharaohCriminalContext *c, int32_t id)
{
    return pharaoh_nv_rec(c->walkers, PHARAOH_NV_WALKER_STRIDE, id);
}

static void reset_crime(PharaohCriminalContext *c, uint8_t *b)
{
    pharaoh_nv_set_i32(b, B_CRIME, pharaoh_nv_i32(c->house_models,
        (size_t)pharaoh_nv_i16(b, B_SUBTYPE) * HOUSE_MODEL_STRIDE + HOUSE_CRIME));
}

static int is_inhabited_house(const uint8_t *b)
{
    return pharaoh_nv_u8(b, B_STATE) == 1 && pharaoh_nv_u8(b, B_HOUSE_SIZE) != 0 &&
        pharaoh_nv_i16(b, B_HOUSE_POP) != 0;
}

void pharaoh_criminals_update(PharaohCriminalContext *c)
{
    static const double two_percent = 0.0199999995529651641845703125; /* float 0x0056F568 */
    static const double one = 1.0;
    int32_t budget, robbers = 3, id;
    if (++*c->tick < 10)
        return;
    *c->tick = 0;
    budget = pharaoh_x87_i32_multiply_pair(pharaoh_nv_i32(c->players,
        (size_t)*c->current_player * PLAYER_STRIDE + PLAYER_POPULATION), &two_percent, &one);
    for (id = 1; id <= *c->highest_building; ++id) {
        uint8_t *b = building(c, id);
        if (budget == 0)
            return;
        if (!is_inhabited_house(b) || pharaoh_nv_i32(b, B_CRIME) != 1000)
            continue;
        pharaoh_criminals_spawn(c, id,
            (uint8_t)(pharaoh_criminals_robbers_have_target(c) && robbers != 0));
        --budget;
        reset_crime(c, b);
        if (robbers > 0)
            --robbers;
    }
}

void pharaoh_criminals_spawn_worst(PharaohCriminalContext *c, int32_t count)
{
    int32_t highest = *c->highest_building;
    for (; count > 0; --count) {
        int32_t id = 1, best = 0, best_crime = 0;
        for (; id <= highest; ++id) {
            uint8_t *b = building(c, id);
            int16_t criminal;
            if (!is_inhabited_house(b))
                continue;
            criminal = pharaoh_nv_i16(b, B_CRIMINAL);
            if (criminal > 0) {
                const uint8_t *w = walker(c, criminal);
                if (pharaoh_nv_u8(w, W_STATE) != 0 &&
                    (pharaoh_nv_u8(w, W_TYPE) == THIEF || pharaoh_nv_u8(w, W_TYPE) == ROBBER) &&
                    pharaoh_nv_i16(w, W_HOME) == id)
                    continue;
                pharaoh_nv_set_i16(b, B_CRIMINAL, 0);
            }
            if (pharaoh_nv_i32(b, B_CRIME) > best_crime) {
                best_crime = pharaoh_nv_i32(b, B_CRIME);
                best = id;
            }
        }
        if (best > 0) {
            pharaoh_criminals_spawn(c, best, pharaoh_criminals_robbers_have_target(c));
            highest = *c->highest_building;
            reset_crime(c, building(c, id)); /* native uses the post-scan index */
        }
    }
}

uint8_t pharaoh_criminals_robbers_have_target(PharaohCriminalContext *c)
{
    /* Jump table 0x00469E18 for resources 0..0x1D; 0 = valuable. */
    static const uint8_t ignored[30] = { 0,1,1,1,1,1,1,0,1,0,1,1,0,1,0,1,0,0,0,0,1,1,0,0,0,0,1,0,1,0 };
    const uint8_t kind = (*c->scenario)[4];
    int32_t r;
    c->select_text(c->user, 0x133, *c->robber_warning);
    if (kind == 'A' || kind == 'V') {
        int32_t id;
        for (id = 1; id <= *c->highest_building; ++id) {
            const uint8_t *b = building(c, id);
            const int16_t type = pharaoh_nv_i16(b, B_TYPE);
            if ((type == 0xde || type == 0xe5 || type == 0xea || type == 0xeb || type == 0xec) &&
                pharaoh_nv_i16(b, B_LINK) == -1)
                return 1;
        }
    }
    for (r = 0; r < 0x23; ++r)
        if (r <= 0x1d && !ignored[r] && c->resources[r] > 0)
            return 1;
    return 0;
}

static int keeps_walker(PharaohCriminalContext *c, int32_t building_id, int16_t id, uint8_t type)
{
    const uint8_t *w = walker(c, id);
    return pharaoh_nv_u8(w, W_STATE) != 0 &&
        (pharaoh_nv_u8(w, W_TYPE) == type || pharaoh_nv_u8(w, W_TYPE) == 0) &&
        pharaoh_nv_i16(w, W_HOME) == building_id;
}

void pharaoh_criminals_spawn(PharaohCriminalContext *c, int32_t building_id, uint8_t robber)
{
    uint8_t *b = building(c, building_id);
    int32_t w;
    if (pharaoh_nv_i16(b, B_CRIMINAL) > 0) {
        if (keeps_walker(c, building_id, pharaoh_nv_i16(b, B_CRIMINAL), THIEF))
            return;
        pharaoh_nv_set_i16(b, B_CRIMINAL, 0);
    }
    if (pharaoh_nv_i16(b, B_CRIMINAL) > 0) {
        if (keeps_walker(c, building_id, pharaoh_nv_i16(b, B_CRIMINAL), ROBBER))
            return;
        pharaoh_nv_set_i16(b, B_CRIMINAL, 0);
    }
    if (!c->road_within(c->user, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y),
            pharaoh_nv_u8(b, B_SIZE), 2))
        return;
    w = c->create_walker(c->user, pharaoh_nv_u8(b, B_OWNER), robber ? ROBBER : THIEF,
        *c->road_x, *c->road_y, 4);
    if (w == 0)
        return;
    pharaoh_nv_set_i16(b, B_CRIMINAL, (int16_t)w);
    pharaoh_nv_set_u8(walker(c, w), W_ACTION, 8);
    pharaoh_nv_set_i16(walker(c, w), W_HOME, (int16_t)building_id);
    pharaoh_nv_set_i16(walker(c, w), W_WAIT, (int16_t)((pharaoh_nv_u8(b, B_RANDOM) & 0x0f) + 10));
}
