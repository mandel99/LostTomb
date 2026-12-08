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

enum {
    MAP_STRIDE = 228, ABU_SIMBEL_OPEN_GROUND = 9, LIGHTHOUSE_TOWER = 0,
    TERRAIN_MONUMENT_ROCK = 0x20000002, TERRAIN_ROCK = 2,
    TERRAIN_GROUNDWATER = 0x80, FOOTPRINT_KEEP = 0xe0, EDGE_KEEP = 0xc0,
    EDGE_DRAW_TILE = 0x40
};

/* Complete C translation of Pharaoh.exe 0x00401480 (Abu Simbel) and
 * 0x004E6660 (lighthouse): each tile is removed singly; Abu Simbel sets the
 * one-tile removal size first and restores rock under every non-open part,
 * the lighthouse restores rock under its tower. */
void pharaoh_abu_simbel_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{
    const PharaohMonumentStageBuilding *b = &c->buildings[building];
    const PharaohMonumentPartDesc *part = &parts[b->subtype];
    int32_t i, j;
    for (i = 0; i < part->size; ++i) for (j = 0; j < part->size; ++j) {
        int32_t x = b->x + i, y = b->y + j;
        *c->tile_columns = 1; *c->tile_rows = 1;
        c->remove_tile(c->user_data, building, x, y);
        if (part->kind != ABU_SIMBEL_OPEN_GROUND)
            c->set_terrain(c->user_data, x, y, TERRAIN_MONUMENT_ROCK);
    }
}

void pharaoh_lighthouse_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{
    const PharaohMonumentStageBuilding *b = &c->buildings[building];
    const PharaohMonumentPartDesc *part = &parts[b->subtype];
    int32_t i, j;
    for (i = 0; i < part->size; ++i) for (j = 0; j < part->size; ++j) {
        int32_t x = b->x + i, y = b->y + j;
        c->remove_tile(c->user_data, building, x, y);
        if (part->kind == LIGHTHOUSE_TOWER)
            c->set_terrain(c->user_data, x, y, TERRAIN_ROCK);
    }
}

/* Complete C translation of Pharaoh.exe 0x0040D890. */
void pharaoh_library_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{
    const PharaohMonumentStageBuilding *b = &c->buildings[building];
    const int32_t *size = &parts[b->subtype].size;
    int32_t x = b->x, y = b->y, i, j;
    *c->tile_rows = *size; *c->tile_columns = *size;
    c->remove_tile(c->user_data, building, x, y);
    for (i = 0; i < *size; ++i) for (j = 0; j < *size; ++j)
        c->remove_tile(c->user_data, building, x + i, y + j);
}

/* Complete C translation of Pharaoh.exe 0x00416FB0. */
void pharaoh_caesareum_remove_tiles(PharaohMonumentTileContext *c,
    const PharaohMonumentPartDesc *parts, int32_t building)
{
    const PharaohMonumentStageBuilding *b = &c->buildings[building];
    const int32_t *size = &parts[b->subtype].size;
    int32_t x = b->x, y = b->y, i, j;
    *c->tile_rows = 1; *c->tile_columns = 1;
    for (i = 0; i < *size; ++i) for (j = 0; j < *size; ++j)
        c->remove_tile(c->user_data, building, x + i, y + j);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00546660: clears the
 * part's map cells and leaves monument rock, or groundwater under the last
 * (shaft) part. */
void pharaoh_royal_tomb_clear_tiles(PharaohMonumentTileContext *c,
    int32_t building, const PharaohRoyalTombPartDesc *descs, int32_t last_part)
{
    const PharaohMonumentStageBuilding *b = &c->buildings[building];
    int32_t part = b->subtype, i, j;
    const int32_t *size = &descs[part].size;
    uint32_t terrain = part != last_part ? TERRAIN_MONUMENT_ROCK :
        TERRAIN_GROUNDWATER;
    for (i = 0; i < *size; ++i) for (j = 0; j < *size; ++j) {
        int32_t offset = *c->map_grid_start + (b->y + j) * MAP_STRIDE + b->x + i;
        c->building_ids[offset] = 0; c->terrain[offset] = 0;
        c->bitfields[offset] &= FOOTPRINT_KEEP;
        c->canals[offset] = 0; c->sprite[offset] = 0;
        c->edge[offset] = (uint8_t)((c->edge[offset] & EDGE_KEEP) |
            EDGE_DRAW_TILE);
        c->building_damage[offset] = 0; c->terrain[offset] = terrain;
    }
}

/* Complete C translations of Pharaoh.exe 0x00545720, 0x00558BC0,
 * 0x00555E60 and 0x0054F450. */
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
