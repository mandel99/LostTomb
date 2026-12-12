/* House merging, expansion and splitting (Pharaoh.exe 0x0046B840..0x0046CCF0). */
#include "pharaoh/building/house_merge.h"
#include "pharaoh/map/terrain_flags.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/building/building_state_ids.h"

enum {
    STOCK_SLOTS = 12, GRID_WIDTH = 228, HOUSE_1X1 = 0x13
};

static PharaohBuildingTypeRecord *building(PharaohHouseMergeContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

static int32_t level_image(PharaohHouseMergeContext *c, const PharaohBuildingTypeRecord *b)
{
    const int16_t level = b->subtype;
    return c->image_groups[c->level_group[level] * 2] + c->level_offset[level];
}

static int32_t parity(PharaohHouseMergeContext *c, const PharaohBuildingTypeRecord *b)
{
    return c->tile_variant[b->grid_offset] & 1;
}

int32_t pharaoh_house_try_merge(PharaohHouseMergeContext *c, int32_t building_id)
{
    PharaohBuildingTypeRecord *b = building(c, building_id);
    int32_t matches = 0, i;
    if (b->house_is_merged != 0 || (c->tile_variant[b->grid_offset] & 7) >= 5)
        return 0;
    for (i = 0; i < 4; ++i) {
        const int32_t tile = c->tile_offsets[i] + b->grid_offset;
        int32_t other;
        const PharaohBuildingTypeRecord *o;
        if (!(c->terrain[tile] & TerrainFlagBuilding))
            continue;
        other = c->building_ids[tile];
        o = building(c, other);
        if (other == building_id || (o->state == BuildingStateInUse &&
                o->house_size != 0 &&
                o->subtype == b->subtype &&
                o->house_is_merged == 0))
            ++matches;
    }
    if (matches != 4)
        return 0;
    *c->expansion_x = b->x + c->expansion_delta[0];
    *c->expansion_y = b->y + c->expansion_delta[1];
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
        const PharaohBuildingTypeRecord *o;
        if (!(c->terrain[tile] & TerrainFlagBuilding))
            continue;
        other = c->building_ids[tile];
        o = building(c, other);
        if (other == building_id || o->house_size == 0)
            continue;
        if (o->house_is_merged == 1)
            pharaoh_house_split_merged(c, other);
        else if (o->size == 2)
            pharaoh_house_split_2x2(c, other);
        else if (o->size == 3)
            pharaoh_house_split_3x3(c, other);
    }
}

static void absorb(PharaohHouseMergeContext *c, PharaohBuildingTypeRecord *b, int16_t people)
{
    int32_t i;
    b->house_population = (int16_t)(b->house_population + people);
    for (i = 0; i < STOCK_SLOTS; ++i)
        b->house_inventory[i] =
            (int16_t)(b->house_inventory[i] + (int16_t)c->stock_totals[i]);
}

static void move_to_expansion(PharaohHouseMergeContext *c, int32_t id, PharaohBuildingTypeRecord *b)
{
    c->clear_tiles(c->user, id, b->x, b->y);
    b->x = (int16_t)*c->expansion_x;
    b->y = (int16_t)*c->expansion_y;
    b->grid_offset = *c->grid_start + *c->expansion_y * GRID_WIDTH + *c->expansion_x;
}

static void expand(PharaohHouseMergeContext *c, int32_t id, int16_t people, int16_t type,
    int16_t level, uint8_t size, int with_parity)
{
    PharaohBuildingTypeRecord *b = building(c, id);
    int32_t image;
    b->building_type = type;
    b->subtype = level;
    b->size = size;
    b->house_size = size;
    absorb(c, b, people);
    image = (with_parity ? parity(c, b) : 0) + level_image(c, b);
    move_to_expansion(c, id, b);
    c->place_square(c->user, id, b->x, b->y, size, size,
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
    PharaohBuildingTypeRecord *b = building(c, building_id);
    const int16_t level = b->subtype;
    int32_t image;
    b->size = 2;
    b->house_size = 2;
    absorb(c, b, people);
    image = c->image_groups[c->level_group[level] * 2] + (c->level_offset[level] != 0 ? 5 : 4);
    move_to_expansion(c, building_id, b);
    b->house_is_merged = 1;
    c->place_square(c->user, building_id, b->x, b->y, 2, 2,
        image, 8);
}

/* Shared split: the parent keeps remainder + quotient, every child gets the
   quotient; children are allocated in row order over an n x n footprint. */
static void split(PharaohHouseMergeContext *c, int32_t id, int32_t n, int16_t new_type)
{
    PharaohBuildingTypeRecord *b = building(c, id);
    const int32_t parts = n * n;
    const int32_t people = b->house_population;
    int32_t share[STOCK_SLOTS], rest[STOCK_SLOTS], i, base_image, x, y, row, col;
    for (i = 0; i < STOCK_SLOTS; ++i) {
        const int32_t v = b->house_inventory[i];
        share[i] = v / parts;
        rest[i] = v % parts;
    }
    c->clear_tiles(c->user, id, b->x, b->y);
    if (new_type >= 0) {
        b->building_type = new_type;
        b->subtype = 9;
    }
    b->size = 1;
    b->house_size = 1;
    b->house_is_merged = 0;
    b->house_population = (int16_t)(people % parts + people / parts);
    for (i = 0; i < STOCK_SLOTS; ++i)
        b->house_inventory[i] = (int16_t)((int16_t)rest[i] + (int16_t)share[i]);
    b->distance_from_entry = 0;
    base_image = level_image(c, b);
    c->place_square(c->user, id, b->x, b->y, 1, 1,
        parity(c, b) + base_image, 8);
    x = b->x;
    y = b->y;
    for (row = 0; row < n; ++row) {
        for (col = row == 0 ? 1 : 0; col < n; ++col) {
            const int32_t child = c->allocate(c->user, *c->current_player,
                new_type >= 0 ? new_type : b->building_type, x + col, y + row, 0, 0);
            PharaohBuildingTypeRecord *k = building(c, child);
            k->house_population = (int16_t)(people / parts);
            for (i = 0; i < STOCK_SLOTS; ++i)
                k->house_inventory[i] = (int16_t)share[i];
            k->distance_from_entry = 0;
            c->place_square(c->user, child, k->x, k->y, 1, 1,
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
    PharaohBuildingTypeRecord *b = building(c, id);
    const int32_t people = b->house_population, m = n - 1;
    int32_t share[STOCK_SLOTS], rest[STOCK_SLOTS], i, x, y, origin, image;
    for (i = 0; i < STOCK_SLOTS; ++i) {
        const int32_t v = b->house_inventory[i];
        share[i] = v / parts;
        rest[i] = v % parts;
    }
    c->clear_tiles(c->user, id, b->x, b->y);
    b->building_type = type;
    b->subtype = level;
    b->size = (uint8_t)m;
    b->house_size = (uint8_t)m;
    b->house_is_merged = 0;
    b->house_population = (int16_t)(people / parts + people % parts);
    for (i = 0; i < STOCK_SLOTS; ++i)
        b->house_inventory[i] = (int16_t)((int16_t)rest[i] + (int16_t)share[i]);
    b->distance_from_entry = 0;
    image = (with_parity ? parity(c, b) : 0) + level_image(c, b);
    c->place_square(c->user, id, b->x, b->y, m, m, image, 8);
    x = b->x;
    y = b->y;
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
