#include "pharaoh/monuments/tile_removal.h"

/* Complete zero-callee C translation of Pharaoh.exe 0x004EE6C0. */
void pharaoh_pyramid_stamp_footprint(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, int32_t map_width, int32_t map_height,
    int32_t grid_start, const int32_t *farm_display_tile_offsets,
    uint32_t *terrain, int16_t *building_ids,
    int32_t *map_ring_search_tile)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    const uint32_t size = building->size;
    const int32_t x = building->x;
    const int32_t y = building->y;
    uint32_t row;
    uint32_t column;
    int32_t base;
    if (x < 0 || y < 0 ||
        (int32_t)((uint32_t)x + size - 1u) >= map_width ||
        (int32_t)((uint32_t)y + size - 1u) >= map_height) return;
    base = grid_start + y * 228 + x;
    *map_ring_search_tile = base;
    for (row = 0; row < size; ++row) {
        for (column = 0; column < size; ++column) {
            const int32_t tile = base +
                farm_display_tile_offsets[row * 12u + column * 2u];
            terrain[tile] |= UINT32_C(0x10000008);
            building_ids[tile] = (int16_t)building_id;
        }
    }
}

static void remove_singly(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building, bool abu_simbel)
{
    const PharaohMonumentBuilding *b = &c->buildings[building];
    const PharaohMonumentPartDesc *part = &parts[b->subtype];
    int32_t i, j;
    for (i = 0; i < part->size; ++i) for (j = 0; j < part->size; ++j) {
        int32_t x = b->x + i, y = b->y + j;
        c->tile_size_x = 1; c->tile_size_y = 1;
        c->remove_tile(c->user_data, building, x, y);
        if (abu_simbel && part->kind != c->open_ground_kind)
            c->set_terrain(c->user_data, x, y, c->monument_rock_terrain);
        else if (!abu_simbel && part->kind == c->lighthouse_tower_kind)
            c->set_terrain(c->user_data, x, y, c->rock_terrain);
    }
}

void pharaoh_abu_simbel_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{ remove_singly(c, parts, building, true); }

void pharaoh_lighthouse_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{ remove_singly(c, parts, building, false); }

void pharaoh_library_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{
    const PharaohMonumentBuilding *b = &c->buildings[building];
    int32_t size = parts[b->subtype].size, i, j;
    c->tile_size_x = size; c->tile_size_y = size;
    c->remove_tile(c->user_data, building, b->x, b->y);
    for (i = 0; i < size; ++i) for (j = 0; j < size; ++j)
        c->remove_tile(c->user_data, building, b->x + i, b->y + j);
}

void pharaoh_caesareum_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{
    const PharaohMonumentBuilding *b = &c->buildings[building];
    int32_t size = parts[b->subtype].size, i, j;
    c->tile_size_x = 1; c->tile_size_y = 1;
    for (i = 0; i < size; ++i) for (j = 0; j < size; ++j)
        c->remove_tile(c->user_data, building, b->x + i, b->y + j);
}

void pharaoh_royal_tomb_clear_tiles(PharaohMonumentTileContext *c,
    int32_t building, const PharaohMonumentPartDesc *descs, int32_t last_part)
{
    const PharaohMonumentBuilding *b = &c->buildings[building];
    int32_t part = b->subtype, size = descs[part].size, i, j;
    uint32_t terrain = part != last_part ? c->monument_rock_terrain :
        c->groundwater_terrain;
    for (i = 0; i < size; ++i) for (j = 0; j < size; ++j) {
        int32_t offset = b->x + i + (b->y + j) * c->grid_width;
        c->building_ids[offset] = 0; c->terrain[offset] = 0;
        c->bitfields[offset] &= c->destroyed_bitfield_keep;
        c->canals[offset] = 0; c->building_damage[offset] = 0;
        c->edge[offset] = (uint8_t)((c->edge[offset] & c->destroyed_edge_keep) |
            c->edge_draw_tile);
        c->sprite[offset] = 0; c->terrain[offset] = terrain;
    }
}

void pharaoh_small_royal_tomb_clear_tiles(PharaohMonumentTileContext *c,
    int32_t building)
{ pharaoh_royal_tomb_clear_tiles(c, building, c->small_tomb_descs, c->small_last_part); }
void pharaoh_medium_royal_tomb_clear_tiles(PharaohMonumentTileContext *c,
    int32_t building)
{ pharaoh_royal_tomb_clear_tiles(c, building, c->medium_tomb_descs, c->medium_last_part); }
void pharaoh_large_royal_tomb_clear_tiles(PharaohMonumentTileContext *c,
    int32_t building)
{ pharaoh_royal_tomb_clear_tiles(c, building, c->large_tomb_descs, c->large_last_part); }
void pharaoh_grand_royal_tomb_clear_tiles(PharaohMonumentTileContext *c,
    int32_t building)
{ pharaoh_royal_tomb_clear_tiles(c, building, c->grand_tomb_descs, c->grand_last_part); }
