#include "monuments/TileRemoval.h"

/* Complete zero-callee C translation of Pharaoh.exe 0x004EE6C0. */
void PyramidStampFootprint(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, int32_t mapWidth, int32_t mapHeight,
    int32_t gridStart, const int32_t *farmDisplayTileOffsets,
    uint32_t *terrain, int16_t *buildingIds,
    int32_t *mapRingSearchTile)
{
    const BuildingTypeRecord *building = &buildings[buildingId];
    const uint32_t size = building->size;
    const int32_t x = building->x;
    const int32_t y = building->y;
    uint32_t row;
    uint32_t column;
    int32_t base;
    if (x < 0 || y < 0 ||
        (int32_t)((uint32_t)x + size - 1u) >= mapWidth ||
        (int32_t)((uint32_t)y + size - 1u) >= mapHeight) return;
    base = gridStart + y * 228 + x;
    *mapRingSearchTile = base;
    for (row = 0; row < size; ++row) {
        for (column = 0; column < size; ++column) {
            const int32_t tile = base +
                farmDisplayTileOffsets[row * 12u + column * 2u];
            terrain[tile] |= UINT32_C(0x10000008);
            buildingIds[tile] = (int16_t)buildingId;
        }
    }
}

enum {
    MapStride = 228, AbuSimbelOpenGround = 9, LighthouseTower = 0,
    TerrainMonumentRock = 0x20000002, TerrainRock = 2,
    TerrainGroundwater = 0x80, FootprintKeep = 0xe0, EdgeKeep = 0xc0,
    EdgeDrawTile = 0x40
};

/* Complete C translation of Pharaoh.exe 0x00401480 (Abu Simbel) and
 * 0x004E6660 (lighthouse): each tile is removed singly; Abu Simbel sets the
 * one-tile removal size first and restores rock under every non-open part,
 * the lighthouse restores rock under its tower. */
void AbuSimbelRemoveTiles(MonumentTileContext *c,
    const MonumentPartDesc *parts, int32_t building)
{
    const MonumentStageBuilding *b = &c->buildings[building];
    const MonumentPartDesc *part = &parts[b->subtype];
    int32_t i, j;
    for (i = 0; i < part->size; ++i) for (j = 0; j < part->size; ++j) {
        int32_t x = b->x + i, y = b->y + j;
        *c->tileColumns = 1; *c->tileRows = 1;
        c->removeTile(c->userData, building, x, y);
        if (part->kind != AbuSimbelOpenGround)
            c->setTerrain(c->userData, x, y, TerrainMonumentRock);
    }
}

void LighthouseRemoveTiles(MonumentTileContext *c,
    const MonumentPartDesc *parts, int32_t building)
{
    const MonumentStageBuilding *b = &c->buildings[building];
    const MonumentPartDesc *part = &parts[b->subtype];
    int32_t i, j;
    for (i = 0; i < part->size; ++i) for (j = 0; j < part->size; ++j) {
        int32_t x = b->x + i, y = b->y + j;
        c->removeTile(c->userData, building, x, y);
        if (part->kind == LighthouseTower)
            c->setTerrain(c->userData, x, y, TerrainRock);
    }
}

/* Complete C translation of Pharaoh.exe 0x0040D890. */
void LibraryRemoveTiles(MonumentTileContext *c,
    const MonumentPartDesc *parts, int32_t building)
{
    const MonumentStageBuilding *b = &c->buildings[building];
    const int32_t *size = &parts[b->subtype].size;
    int32_t x = b->x, y = b->y, i, j;
    *c->tileRows = *size; *c->tileColumns = *size;
    c->removeTile(c->userData, building, x, y);
    for (i = 0; i < *size; ++i) for (j = 0; j < *size; ++j)
        c->removeTile(c->userData, building, x + i, y + j);
}

/* Complete C translation of Pharaoh.exe 0x00416FB0. */
void CaesareumRemoveTiles(MonumentTileContext *c,
    const MonumentPartDesc *parts, int32_t building)
{
    const MonumentStageBuilding *b = &c->buildings[building];
    const int32_t *size = &parts[b->subtype].size;
    int32_t x = b->x, y = b->y, i, j;
    *c->tileRows = 1; *c->tileColumns = 1;
    for (i = 0; i < *size; ++i) for (j = 0; j < *size; ++j)
        c->removeTile(c->userData, building, x + i, y + j);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00546660: clears the
 * part's map cells and leaves monument rock, or groundwater under the last
 * (shaft) part. */
void RoyalTombClearTiles(MonumentTileContext *c,
    int32_t building, const RoyalTombPartDesc *descs, int32_t lastPart)
{
    const MonumentStageBuilding *b = &c->buildings[building];
    int32_t part = b->subtype, i, j;
    const int32_t *size = &descs[part].size;
    uint32_t terrain = part != lastPart ? TerrainMonumentRock :
        TerrainGroundwater;
    for (i = 0; i < *size; ++i) for (j = 0; j < *size; ++j) {
        int32_t offset = *c->mapGridStart + (b->y + j) * MapStride + b->x + i;
        c->buildingIds[offset] = 0; c->terrain[offset] = 0;
        c->bitfields[offset] &= FootprintKeep;
        c->canals[offset] = 0; c->sprite[offset] = 0;
        c->edge[offset] = (uint8_t)((c->edge[offset] & EdgeKeep) |
            EdgeDrawTile);
        c->buildingDamage[offset] = 0; c->terrain[offset] = terrain;
    }
}

/* Complete C translations of Pharaoh.exe 0x00545720, 0x00558BC0,
 * 0x00555E60 and 0x0054F450. */
void SmallRoyalTombClearTiles(MonumentTileContext *c,
    int32_t building)
{ RoyalTombClearTiles(c, building, c->smallTombDescs, c->smallLastPart); }
void MediumRoyalTombClearTiles(MonumentTileContext *c,
    int32_t building)
{ RoyalTombClearTiles(c, building, c->mediumTombDescs, c->mediumLastPart); }
void LargeRoyalTombClearTiles(MonumentTileContext *c,
    int32_t building)
{ RoyalTombClearTiles(c, building, c->largeTombDescs, c->largeLastPart); }
void GrandRoyalTombClearTiles(MonumentTileContext *c,
    int32_t building)
{ RoyalTombClearTiles(c, building, c->grandTombDescs, c->grandLastPart); }
