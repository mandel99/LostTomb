/* House merging, expansion and splitting (Pharaoh.exe 0x0046B840..0x0046CCF0). */
#include "pharaoh/building/house_merge.h"

#include "pharaoh/core/native_field_view.h"

enum {
    B_STATE = 0x00, B_SIZE = 0x03, B_MERGED = 0x04, B_HOUSE_SIZE = 0x05, B_X = 0x06, B_Y = 0x08,
    B_GRID = 0x0c, B_TYPE = 0x10, B_LEVEL = 0x12, B_POPULATION = 0x1c, B_ENTRY = 0x20,
    B_STOCK = 0x54, STOCK_SLOTS = 12, GRID_WIDTH = 228, HOUSE_1X1 = 0x13
};

static uint8_t *building(PharaohHouseMergeContext *c, int32_t id)
{
    return pharaoh_nv_rec(c->buildings, PHARAOH_NV_BUILDING_STRIDE, id);
}

static int32_t level_image(PharaohHouseMergeContext *c, const uint8_t *b)
{
    const int16_t level = pharaoh_nv_i16(b, B_LEVEL);
    return c->image_groups[c->level_group[level] * 2] + c->level_offset[level];
}

static int32_t parity(PharaohHouseMergeContext *c, const uint8_t *b)
{
    return c->tile_variant[pharaoh_nv_i32(b, B_GRID)] & 1;
}

int32_t pharaoh_house_try_merge(PharaohHouseMergeContext *c, int32_t building_id)
{
    uint8_t *b = building(c, building_id);
    int32_t matches = 0, i;
    if (pharaoh_nv_u8(b, B_MERGED) != 0 || (c->tile_variant[pharaoh_nv_i32(b, B_GRID)] & 7) >= 5)
        return 0;
    for (i = 0; i < 4; ++i) {
        const int32_t tile = c->tile_offsets[i] + pharaoh_nv_i32(b, B_GRID);
        int32_t other;
        const uint8_t *o;
        if (!(c->terrain[tile] & 8))
            continue;
        other = c->building_ids[tile];
        o = building(c, other);
        if (other == building_id || (pharaoh_nv_u8(o, B_STATE) == 1 &&
                pharaoh_nv_u8(o, B_HOUSE_SIZE) != 0 &&
                pharaoh_nv_i16(o, B_LEVEL) == pharaoh_nv_i16(b, B_LEVEL) &&
                pharaoh_nv_u8(o, B_MERGED) == 0))
            ++matches;
    }
    if (matches != 4)
        return 0;
    *c->expansion_x = pharaoh_nv_i16(b, B_X) + c->expansion_delta[0];
    *c->expansion_y = pharaoh_nv_i16(b, B_Y) + c->expansion_delta[1];
    pharaoh_house_merge_to_2x2(c, building_id, (int16_t)c->collect_stock(c->user, building_id, 4));
    return 1;
}

void pharaoh_house_split_neighbours(PharaohHouseMergeContext *c, int32_t building_id,
    int32_t tiles)
{
    const int32_t origin = *c->expansion_x + *c->expansion_y * GRID_WIDTH + *c->grid_start;
    int32_t i;
    for (i = 0; i < tiles; ++i) {
        const int32_t tile = c->tile_offsets[i] + origin;
        int32_t other;
        const uint8_t *o;
        if (!(c->terrain[tile] & 8))
            continue;
        other = c->building_ids[tile];
        o = building(c, other);
        if (other == building_id || pharaoh_nv_u8(o, B_HOUSE_SIZE) == 0)
            continue;
        if (pharaoh_nv_u8(o, B_MERGED) == 1)
            pharaoh_house_split_merged(c, other);
        else if (pharaoh_nv_u8(o, B_SIZE) == 2)
            pharaoh_house_split_2x2(c, other);
        else if (pharaoh_nv_u8(o, B_SIZE) == 3)
            pharaoh_house_split_3x3(c, other);
    }
}

static void absorb(PharaohHouseMergeContext *c, uint8_t *b, int16_t people)
{
    int32_t i;
    pharaoh_nv_set_i16(b, B_POPULATION, (int16_t)(pharaoh_nv_i16(b, B_POPULATION) + people));
    for (i = 0; i < STOCK_SLOTS; ++i)
        pharaoh_nv_set_i16(b, B_STOCK + 2 * (size_t)i,
            (int16_t)(pharaoh_nv_i16(b, B_STOCK + 2 * (size_t)i) + (int16_t)c->stock_totals[i]));
}

static void move_to_expansion(PharaohHouseMergeContext *c, int32_t id, uint8_t *b)
{
    c->clear_tiles(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y));
    pharaoh_nv_set_i16(b, B_X, (int16_t)*c->expansion_x);
    pharaoh_nv_set_i16(b, B_Y, (int16_t)*c->expansion_y);
    pharaoh_nv_set_i32(b, B_GRID, *c->grid_start + *c->expansion_y * GRID_WIDTH + *c->expansion_x);
}

static void expand(PharaohHouseMergeContext *c, int32_t id, int16_t people, int16_t type,
    int16_t level, uint8_t size, int with_parity)
{
    uint8_t *b = building(c, id);
    int32_t image;
    pharaoh_nv_set_i16(b, B_TYPE, type);
    pharaoh_nv_set_i16(b, B_LEVEL, level);
    pharaoh_nv_set_u8(b, B_SIZE, size);
    pharaoh_nv_set_u8(b, B_HOUSE_SIZE, size);
    absorb(c, b, people);
    image = (with_parity ? parity(c, b) : 0) + level_image(c, b);
    move_to_expansion(c, id, b);
    c->place_square(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), size, size,
        image, 8);
}

void pharaoh_house_expand_to_2x2(PharaohHouseMergeContext *c, int32_t building_id, int16_t people)
{
    expand(c, building_id, people, 0x14, 10, 2, 1);
}

void pharaoh_house_expand_to_3x3(PharaohHouseMergeContext *c, int32_t building_id, int16_t people)
{
    expand(c, building_id, people, 0x18, 0xe, 3, 0);
}

void pharaoh_house_expand_to_4x4(PharaohHouseMergeContext *c, int32_t building_id, int16_t people)
{
    expand(c, building_id, people, 0x1c, 0x12, 4, 0);
}

void pharaoh_house_merge_to_2x2(PharaohHouseMergeContext *c, int32_t building_id, int16_t people)
{
    uint8_t *b = building(c, building_id);
    const int16_t level = pharaoh_nv_i16(b, B_LEVEL);
    int32_t image;
    pharaoh_nv_set_u8(b, B_SIZE, 2);
    pharaoh_nv_set_u8(b, B_HOUSE_SIZE, 2);
    absorb(c, b, people);
    image = c->image_groups[c->level_group[level] * 2] + (c->level_offset[level] != 0 ? 5 : 4);
    move_to_expansion(c, building_id, b);
    pharaoh_nv_set_u8(b, B_MERGED, 1);
    c->place_square(c->user, building_id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), 2, 2,
        image, 8);
}

/* Shared split: the parent keeps remainder + quotient, every child gets the
   quotient; children are allocated in row order over an n x n footprint. */
static void split(PharaohHouseMergeContext *c, int32_t id, int32_t n, int16_t new_type)
{
    uint8_t *b = building(c, id);
    const int32_t parts = n * n;
    const int32_t people = pharaoh_nv_i16(b, B_POPULATION);
    int32_t share[STOCK_SLOTS], rest[STOCK_SLOTS], i, base_image, x, y, row, col;
    for (i = 0; i < STOCK_SLOTS; ++i) {
        const int32_t v = pharaoh_nv_i16(b, B_STOCK + 2 * (size_t)i);
        share[i] = v / parts;
        rest[i] = v % parts;
    }
    c->clear_tiles(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y));
    if (new_type >= 0) {
        pharaoh_nv_set_i16(b, B_TYPE, new_type);
        pharaoh_nv_set_i16(b, B_LEVEL, 9);
    }
    pharaoh_nv_set_u8(b, B_SIZE, 1);
    pharaoh_nv_set_u8(b, B_HOUSE_SIZE, 1);
    pharaoh_nv_set_u8(b, B_MERGED, 0);
    pharaoh_nv_set_i16(b, B_POPULATION, (int16_t)(people % parts + people / parts));
    for (i = 0; i < STOCK_SLOTS; ++i)
        pharaoh_nv_set_i16(b, B_STOCK + 2 * (size_t)i, (int16_t)((int16_t)rest[i] + (int16_t)share[i]));
    pharaoh_nv_set_i16(b, B_ENTRY, 0);
    base_image = level_image(c, b);
    c->place_square(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), 1, 1,
        parity(c, b) + base_image, 8);
    x = pharaoh_nv_i16(b, B_X);
    y = pharaoh_nv_i16(b, B_Y);
    for (row = 0; row < n; ++row) {
        for (col = row == 0 ? 1 : 0; col < n; ++col) {
            const int32_t child = c->allocate(c->user, *c->current_player,
                new_type >= 0 ? new_type : pharaoh_nv_i16(b, B_TYPE), x + col, y + row, 0, 0);
            uint8_t *k = building(c, child);
            pharaoh_nv_set_i16(k, B_POPULATION, (int16_t)(people / parts));
            for (i = 0; i < STOCK_SLOTS; ++i)
                pharaoh_nv_set_i16(k, B_STOCK + 2 * (size_t)i, (int16_t)share[i]);
            pharaoh_nv_set_i16(k, B_ENTRY, 0);
            c->place_square(c->user, child, pharaoh_nv_i16(k, B_X), pharaoh_nv_i16(k, B_Y), 1, 1,
                parity(c, k) + base_image, 8);
        }
    }
}

void pharaoh_house_split_merged(PharaohHouseMergeContext *c, int32_t building_id)
{
    split(c, building_id, 2, -1);
}

void pharaoh_house_split_2x2(PharaohHouseMergeContext *c, int32_t building_id)
{
    split(c, building_id, 2, HOUSE_1X1);
}

void pharaoh_house_split_3x3(PharaohHouseMergeContext *c, int32_t building_id)
{
    split(c, building_id, 3, HOUSE_1X1);
}

/* Shrink n x n to (n-1) x (n-1) with the given type/level; parts = 6 or 8. */
static void shrink(PharaohHouseMergeContext *c, int32_t id, int32_t n, int32_t parts,
    int16_t type, int16_t level, int with_parity)
{
    uint8_t *b = building(c, id);
    const int32_t people = pharaoh_nv_i16(b, B_POPULATION), m = n - 1;
    int32_t share[STOCK_SLOTS], rest[STOCK_SLOTS], i, x, y, origin, image;
    for (i = 0; i < STOCK_SLOTS; ++i) {
        const int32_t v = pharaoh_nv_i16(b, B_STOCK + 2 * (size_t)i);
        share[i] = v / parts;
        rest[i] = v % parts;
    }
    c->clear_tiles(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y));
    pharaoh_nv_set_i16(b, B_TYPE, type);
    pharaoh_nv_set_i16(b, B_LEVEL, level);
    pharaoh_nv_set_u8(b, B_SIZE, (uint8_t)m);
    pharaoh_nv_set_u8(b, B_HOUSE_SIZE, (uint8_t)m);
    pharaoh_nv_set_u8(b, B_MERGED, 0);
    pharaoh_nv_set_i16(b, B_POPULATION, (int16_t)(people / parts + people % parts));
    for (i = 0; i < STOCK_SLOTS; ++i)
        pharaoh_nv_set_i16(b, B_STOCK + 2 * (size_t)i, (int16_t)((int16_t)rest[i] + (int16_t)share[i]));
    pharaoh_nv_set_i16(b, B_ENTRY, 0);
    image = (with_parity ? parity(c, b) : 0) + level_image(c, b);
    c->place_square(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), m, m, image, 8);
    x = pharaoh_nv_i16(b, B_X);
    y = pharaoh_nv_i16(b, B_Y);
    origin = *c->grid_start + y * GRID_WIDTH + x;
    for (i = 0; i < n; ++i) {
        c->terrain[origin + m + i * GRID_WIDTH] |= 0x20;
        c->terrain[origin + m * GRID_WIDTH + i] |= 0x20;
    }
    c->refresh_gardens(c->user);
    c->routing_update_citizen_rect(c->user, x, y, x + m, y + m, 1);
    c->routing_update_noncitizen_rect(c->user, x, y, x + m, y + m);
}

void pharaoh_house_shrink_3x3(PharaohHouseMergeContext *c, int32_t building_id)
{
    shrink(c, building_id, 3, 6, 0x17, 0xd, 1);
}

void pharaoh_house_shrink_4x4(PharaohHouseMergeContext *c, int32_t building_id)
{
    shrink(c, building_id, 4, 8, 0x1b, 0x11, 0);
}
