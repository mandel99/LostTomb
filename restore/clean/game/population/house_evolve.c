/* Per-type house evolve/devolve functions of table 0x005DA3D4. */
#include "pharaoh/population/house_evolve.h"

#include <stddef.h>
#include <string.h>

enum {
    RECORD_BYTES = 0x108,
    HOUSE_POPULATION = 0x1c, /* int16 */
    EXPANSION_FLAG = 0x04,   /* byte cleared before the 2x2 expansion */
    DEVOLVE_DELAY = 0x84     /* byte, devolve after it exceeds 1 */
};

static uint8_t *record(const PharaohHouseEvolveContext *c, int32_t house)
{
    return c->buildings + (size_t)house * RECORD_BYTES;
}

static int16_t population(const PharaohHouseEvolveContext *c)
{
    int16_t value;
    memcpy(&value, record(c, *c->house_id) + HOUSE_POPULATION, sizeof value);
    return value;
}

/* Desirability first, then requirements for the current level; a passing
   evolve candidate is re-checked against the next level when `recheck`. */
static int32_t evaluate(const PharaohHouseEvolveContext *c, int recheck)
{
    *c->status = c->check_desirability(c->user, *c->house_id);
    if (c->check_requirements(c->user, *c->house_id, 0) == 0) {
        *c->status = -1;
        return -1;
    }
    if (recheck && *c->status == 1) {
        *c->status = (int32_t)c->check_requirements(c->user, *c->house_id, 1);
    }
    return *c->status;
}

/* Devolve after the delay counter has passed 1; returns 1 when it fired. */
static int devolve_due(const PharaohHouseEvolveContext *c)
{
    uint8_t *delay = record(c, *c->house_id) + DEVOLVE_DELAY;
    if (*delay <= 1) {
        ++*delay;
        return 0;
    }
    *delay = 0;
    return 1;
}

typedef enum { DEVOLVE_TYPE, DEVOLVE_SPLIT_2X2, DEVOLVE_SHRINK_3X3, DEVOLVE_SHRINK_4X4 } Devolve;
typedef enum { EVOLVE_TYPE, EVOLVE_2X2, EVOLVE_3X3, EVOLVE_4X4 } Evolve;

static void expand(PharaohHouseEvolveContext *c, Evolve kind)
{
    const int32_t tiles = kind == EVOLVE_2X2 ? 4 : kind == EVOLVE_3X3 ? 9 : 16;
    int32_t people;
    if (c->can_expand(c->user, *c->house_id, tiles) == 0) return;
    if (kind == EVOLVE_2X2) record(c, *c->house_id)[EXPANSION_FLAG] = 0;
    c->split_neighbours(c->user, *c->house_id, tiles);
    people = c->collect_stock(c->user, *c->house_id, tiles);
    if (kind == EVOLVE_2X2) c->expand_2x2(c->user, *c->house_id, people);
    else if (kind == EVOLVE_3X3) c->expand_3x3(c->user, *c->house_id, people);
    else c->expand_4x4(c->user, *c->house_id, people);
    *c->routing_dirty = 1;
    c->refresh_gardens(c->user);
}

/* Shared body of types 11..28. */
static void evolve(PharaohHouseEvolveContext *c, int merge, Devolve down, int32_t lower,
    Evolve up, int32_t higher)
{
    if (merge) (void)c->try_merge(c->user, *c->house_id);
    if (c->refresh_image(c->user) != 0) return;
    if (evaluate(c, 1) != -1) {
        record(c, *c->house_id)[DEVOLVE_DELAY] = 0;
        if (*c->status == 0) return;
        if (up == EVOLVE_TYPE) c->change_type(c->user, *c->house_id, higher);
        else expand(c, up);
        return;
    }
    if (!devolve_due(c)) return;
    switch (down) {
    case DEVOLVE_SPLIT_2X2: c->split_2x2(c->user, *c->house_id); break;
    case DEVOLVE_SHRINK_3X3: c->shrink_3x3(c->user, *c->house_id); break;
    case DEVOLVE_SHRINK_4X4: c->shrink_4x4(c->user, *c->house_id); break;
    default: c->change_type(c->user, *c->house_id, lower); break;
    }
}

void pharaoh_house_evolve_10(void *context)
{
    PharaohHouseEvolveContext *c = context;
    if (population(c) <= 0) return;
    (void)c->try_merge(c->user, *c->house_id);
    if (c->refresh_image(c->user) != 0) return;
    if (evaluate(c, 1) != 0 && *c->status != -1) c->change_type(c->user, *c->house_id, 11);
}

void pharaoh_house_evolve_11(void *context)
{
    PharaohHouseEvolveContext *c = context;
    if (population(c) <= 0) return;
    evolve(c, 1, DEVOLVE_TYPE, 10, EVOLVE_TYPE, 12);
}

void pharaoh_house_evolve_12(void *c) { evolve(c, 1, DEVOLVE_TYPE, 11, EVOLVE_TYPE, 13); }
void pharaoh_house_evolve_13(void *c) { evolve(c, 1, DEVOLVE_TYPE, 12, EVOLVE_TYPE, 14); }
void pharaoh_house_evolve_14(void *c) { evolve(c, 1, DEVOLVE_TYPE, 13, EVOLVE_TYPE, 15); }
void pharaoh_house_evolve_15(void *c) { evolve(c, 1, DEVOLVE_TYPE, 14, EVOLVE_TYPE, 16); }
void pharaoh_house_evolve_16(void *c) { evolve(c, 1, DEVOLVE_TYPE, 15, EVOLVE_TYPE, 17); }
void pharaoh_house_evolve_17(void *c) { evolve(c, 1, DEVOLVE_TYPE, 16, EVOLVE_TYPE, 18); }
void pharaoh_house_evolve_18(void *c) { evolve(c, 1, DEVOLVE_TYPE, 17, EVOLVE_TYPE, 19); }
void pharaoh_house_evolve_19(void *c) { evolve(c, 1, DEVOLVE_TYPE, 18, EVOLVE_2X2, 0); }
void pharaoh_house_evolve_20(void *c) { evolve(c, 0, DEVOLVE_SPLIT_2X2, 0, EVOLVE_TYPE, 21); }
void pharaoh_house_evolve_21(void *c) { evolve(c, 0, DEVOLVE_TYPE, 20, EVOLVE_TYPE, 22); }
void pharaoh_house_evolve_22(void *c) { evolve(c, 0, DEVOLVE_TYPE, 21, EVOLVE_TYPE, 23); }
void pharaoh_house_evolve_23(void *c) { evolve(c, 0, DEVOLVE_TYPE, 22, EVOLVE_3X3, 0); }
void pharaoh_house_evolve_24(void *c) { evolve(c, 0, DEVOLVE_SHRINK_3X3, 0, EVOLVE_TYPE, 25); }
void pharaoh_house_evolve_25(void *c) { evolve(c, 0, DEVOLVE_TYPE, 24, EVOLVE_TYPE, 26); }
void pharaoh_house_evolve_26(void *c) { evolve(c, 0, DEVOLVE_TYPE, 25, EVOLVE_TYPE, 27); }
void pharaoh_house_evolve_27(void *c) { evolve(c, 0, DEVOLVE_TYPE, 26, EVOLVE_4X4, 0); }
void pharaoh_house_evolve_28(void *c) { evolve(c, 0, DEVOLVE_SHRINK_4X4, 0, EVOLVE_TYPE, 29); }

/* Top level: no next-level re-check; both outcomes select type 28. */
void pharaoh_house_evolve_29(void *context)
{
    PharaohHouseEvolveContext *c = context;
    if (c->refresh_image(c->user) != 0) return;
    if (evaluate(c, 0) != -1) {
        record(c, *c->house_id)[DEVOLVE_DELAY] = 0;
        if (*c->status != 0) c->change_type(c->user, *c->house_id, 28);
        return;
    }
    if (devolve_due(c)) c->change_type(c->user, *c->house_id, 28);
}

void (*const pharaoh_house_evolve_by_type[30])(void *context) = {
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    pharaoh_house_evolve_10, pharaoh_house_evolve_11, pharaoh_house_evolve_12,
    pharaoh_house_evolve_13, pharaoh_house_evolve_14, pharaoh_house_evolve_15,
    pharaoh_house_evolve_16, pharaoh_house_evolve_17, pharaoh_house_evolve_18,
    pharaoh_house_evolve_19, pharaoh_house_evolve_20, pharaoh_house_evolve_21,
    pharaoh_house_evolve_22, pharaoh_house_evolve_23, pharaoh_house_evolve_24,
    pharaoh_house_evolve_25, pharaoh_house_evolve_26, pharaoh_house_evolve_27,
    pharaoh_house_evolve_28, pharaoh_house_evolve_29};
