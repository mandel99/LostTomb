#include "assets/ImageGroups.h"
#include "building/EntertainmentConstruction.h"
#include "map/TerrainFlags.h"

#include "building/ConstructionCommitSupport.h"
#include "core/MemoryStrings.h"
#include "map/TerrainQueries.h"
#include "building/BuildingTypeIds.h"
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(BuildingRecord) == 264 &&
    offsetof(BuildingRecord, prevPartBuildingId) == 0x38 &&
    offsetof(BuildingRecord, nextPartBuildingId) == 0x3a &&
    offsetof(BuildingRecord, venueGridOffset) == 0xd0 &&
    offsetof(BuildingRecord, venueOrientation) == 0xd4 &&
    offsetof(BuildingRecord, venueHasPlaza) == 0xd8 &&
    offsetof(FloodTile, isFloodplain) == 0x18,
    "native entertainment building and transient tile fields");

const int32_t entertainmentBandstandRanks[9] = {
    0, 1, 0, 1, 2, 1, 0, 1, 0
};
const int32_t entertainmentPavilionRanks[16] = {
    0, 1, 1, 0, 1, 2, 2, 1, 1, 2, 2, 1, 0, 1, 1, 0
};
const uint8_t entertainmentPattern2[4] = {1, 1, 1, 1};
const uint8_t entertainmentPattern3[9] = {
    0, 1, 0, 1, 0, 1, 0, 1, 0
};
const uint8_t entertainmentPattern4[16] = {
    0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0
};
const uint8_t entertainmentPattern5[25] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static int32_t Add32(int32_t a, uint32_t b)
{
    return (int32_t)((uint32_t)a + b);
}

static uint32_t VenueExtent(EntertainmentKind kind)
{
    return kind == EntertainmentBooth ? 2u :
        kind == EntertainmentBandstand ? 3u :
        kind == EntertainmentPavilion ? 4u : 5u;
}

uint32_t EntertainmentSiteValid(
    const EntertainmentConstructionContext *c,
    EntertainmentKind kind)
{
    MapSurfaceContext *const s = c->allocation->surface;
    const uint32_t oy = *c->selectionY, ox = *c->selectionX;
    const uint32_t size = VenueExtent(kind);
    uint32_t row, column, mapRow;
    int terrainClear = 1, unoccupied = 1, access = 0;

    if ((int32_t)oy >= (int32_t)(oy + size)) return 0;
    mapRow = ox + oy * 228u;
    for (row = 0; row < size; ++row) {
        for (column = 0; (int32_t)ox < (int32_t)(ox + size) &&
            column < size; ++column) {
            uint32_t tile, terrain;
            const FloodTile *object;
            if (ConstructionVenuePattern((int32_t)column,
                    (int32_t)row, (int32_t)size, c->patternsBySize) != 0 &&
                ConstructionVenueIsCrossing(s->map->terrain,
                    s->map->origin, (int32_t)(ox + column),
                    (int32_t)(oy + row), (int32_t)ox, (int32_t)oy,
                    (int32_t)size)) access = 1;
            /* Origin is reloaded after both genuine child algorithms. */
            tile = (uint32_t)s->map->origin + mapRow + column;
            object = s->floodTiles[tile];
            terrain = s->map->terrain[tile];
            if (object != NULL && object->isFloodplain == 0)
                terrainClear = 0;
            if ((terrain & TerrainMaskNotClearOrFloodplain) != 0 && (terrain & TerrainFlagRoad) == 0)
                terrainClear = 0;
            if (s->buildingIds[tile] > 0) unoccupied = 0;
        }
        mapRow += 228u;
    }
    return access && terrainClear && unoccupied ? 1u : 0u;
}

uint32_t EntertainmentSelectSlot(
    const EntertainmentConstructionContext *c,
    int32_t x, int32_t y, int32_t *outX, int32_t *outY,
    EntertainmentKind primary, EntertainmentKind secondary)
{
    const uint32_t extent = VenueExtent(primary);
    uint32_t rows = 1, columns = 1, rotated = 0, count, index, chosen = 0;
    uint32_t dx, dy, cell;
    int32_t score = 5, locations[50];

    /* Constructor secondary kinds initialize both native fallback words. */
    locations[0] = 0;
    locations[1] = 0;
    if (secondary == EntertainmentBandstand) {
        columns = 2; locations[0] = 1; locations[1] = 1;
    } else if (secondary == EntertainmentPavilion) {
        rows = 2; columns = 2; locations[0] = 2; locations[1] = 2;
    }
    (void)ConstructionVenueFreeSpots(c->occupancy,
        (int32_t)extent, (int32_t)rows, (int32_t)columns, &count, locations);
    if ((int32_t)count <= 0) {
        if (secondary == EntertainmentBandstand) {
            rotated = 1;
            (void)ConstructionVenueFreeSpots(c->occupancy,
                (int32_t)extent, (int32_t)columns, (int32_t)rows,
                &count, locations);
        }
        if ((int32_t)count <= 0) {
            *outX = Add32(x, (uint32_t)locations[0]);
            *outY = Add32(y, (uint32_t)locations[1]);
            return UINT32_MAX;
        }
    }
    for (index = 0; index < count; ++index) {
        int32_t rank;
        if (extent == 2u) break;
        dx = (uint32_t)locations[index * 2u];
        dy = (uint32_t)locations[index * 2u + 1u];
        rank = extent == 3u ? c->bandstandRanks[dx * 3u + dy] :
            extent == 4u ? c->pavilionRanks[dx * 4u + dy] : 0;
        if (rank < score) { score = rank; chosen = index; }
    }
    dx = (uint32_t)locations[chosen * 2u];
    dy = (uint32_t)locations[chosen * 2u + 1u];
    *outX = Add32(x, dx);
    *outY = Add32(y, dy);
    cell = dx * 5u + dy;
    c->occupancy[cell] = 1;
    if (secondary == EntertainmentBandstand)
        c->occupancy[cell + (rotated != 0 ? 5u : 1u)] = 1;
    else if (secondary == EntertainmentPavilion) {
        c->occupancy[cell + 5u] = 1;
        c->occupancy[cell + 1u] = 1;
        c->occupancy[cell + 6u] = 1;
    }
    return rotated;
}

static void FillRoadGrid(const EntertainmentConstructionContext *c,
    int32_t x, int32_t y, EntertainmentKind kind)
{
    const MapTerrainView *const map = c->allocation->surface->map;
    ConstructionVenueFillRoadGrid(c->occupancy, map->terrain,
        map->origin, x, y, (int32_t)kind);
}

static void RestorePreview(const EntertainmentConstructionContext *c)
{
    MapSurfaceContext *const s = c->allocation->surface;
    MemoryCopyForwardWords64(c->backup->savedTerrain,
        s->map->terrain, 0x32c40);
    MemoryCopyForwardWords64(c->backup->savedBytes[0],
        s->canalWater, 0xcb10);
    MemoryCopyForwardWords64(c->backup->savedBytes[1],
        s->propertyFlags, 0xcb10);
    MemoryCopyForwardWords64(c->backup->savedBytes[2],
        s->edgeFlags, 0xcb10);
    MapRestoreFreeTileImages(s, c->backup->savedImages);
}

static void PublishPlaza(const EntertainmentConstructionContext *c,
    uint32_t tile, EntertainmentKind kind, uint16_t id)
{
    MapBindVenueTiles(c->venueTiles, c->allocation->surface);
    MapAddVenuePlazaTiles(c->venueTiles, tile, (int32_t)kind, id);
}

uint32_t EntertainmentBuildBooth(
    const EntertainmentConstructionContext *c,
    uint32_t preview, int32_t x, int32_t y)
{
    MapSurfaceContext *const s = c->allocation->surface;
    uint32_t width = (uint32_t)s->map->width, height, tile, id, image, owner;
    int32_t bx, by;

    if (x >= (int32_t)width) x = (int32_t)(width - 1u);
    height = (uint32_t)s->map->height;
    if (y >= (int32_t)height) y = (int32_t)(height - 1u);
    tile = (uint32_t)s->map->origin + (uint32_t)y * 228u + (uint32_t)x;
    if (EntertainmentSiteValid(c, EntertainmentBooth) == 0)
        return 0;
    FillRoadGrid(c, x, y, EntertainmentBooth);
    if (EntertainmentSelectSlot(c, x, y, &bx, &by,
            EntertainmentBooth, EntertainmentBooth) ==
        UINT32_MAX) return 0;
    if (preview != 0) return 1;
    RestorePreview(c);
    owner = *c->allocation->currentPlayer;
    *c->placedCount = 1;
    id = (uint32_t)BuildingAllocate(c->allocation, owner, Booth,
        bx, by, 0, 0);
    image = s->groups[ImageGroupBooth].firstImage;
    s->buildings[id].venueHasPlaza = 1;
    s->buildings[id].venueGridOffset = tile;
    MapPlaceSurfaceSquare(s, (uint16_t)id, bx, by, 1, 1, image, TerrainFlagBuilding);
    (void)MapBuildingUndoCapture(s->undo, (int32_t)id);
    PublishPlaza(c, tile, EntertainmentBooth, (uint16_t)id);
    return 1;
}

uint32_t EntertainmentBuildBandstand(
    const EntertainmentConstructionContext *c,
    uint32_t preview, int32_t x, int32_t y)
{
    MapSurfaceContext *const s = c->allocation->surface;
    const uint32_t tile = (uint32_t)s->map->origin +
        (uint32_t)y * 228u + (uint32_t)x;
    uint32_t rotation, first, second, booth, image;
    int32_t bx, by, cx, cy, firstImage, secondImage, sx, sy;

    FillRoadGrid(c, x, y, EntertainmentBandstand);
    if (EntertainmentSiteValid(c, EntertainmentBandstand) == 0)
        return 0;
    rotation = EntertainmentSelectSlot(c, x, y, &bx, &by,
        EntertainmentBandstand, EntertainmentBandstand);
    if (rotation == UINT32_MAX) return 0;
    if (EntertainmentSelectSlot(c, x, y, &cx, &cy,
            EntertainmentBandstand, EntertainmentBooth) ==
        UINT32_MAX) return 0;
    if (preview != 0) return 1;
    RestorePreview(c);
    *c->placedCount = 1;
    /* Native valid callers use even view orientations 0..6 and rotation0/1. */
    VenueOrientationImages(*s->orientation, &s->groups[ImageGroupVenueRoad].firstImage,
        (int32_t)rotation, &firstImage, &secondImage);
    first = (uint32_t)BuildingAllocate(c->allocation,
        *c->allocation->currentPlayer, Bandstand, bx, by, 0, 0);
    s->buildings[first].venueHasPlaza = 1;
    s->buildings[first].venueOrientation = (int32_t)rotation;
    s->buildings[first].venueGridOffset = tile;
    MapPlaceSurfaceSquare(s, (uint16_t)first, bx, by,
        1, 1, (uint32_t)firstImage, TerrainFlagBuilding);
    (void)MapBuildingUndoCapture(s->undo, (int32_t)first);
    sx = Add32(bx, rotation != 0 ? 1u : 0u);
    sy = Add32(by, rotation != 0 ? 0u : 1u);
    second = (uint32_t)BuildingAllocate(c->allocation,
        *c->allocation->currentPlayer, Bandstand, sx, sy, 0, 0);
    MapPlaceSurfaceSquare(s, (uint16_t)second, sx, sy,
        1, 1, (uint32_t)secondImage, TerrainFlagBuilding);
    s->buildings[second].venueGridOffset = tile;
    s->buildings[first].venueOrientation = (int32_t)rotation;
    s->buildings[second].venueHasPlaza = 0;
    (void)MapBuildingUndoCapture(s->undo, (int32_t)second);
    booth = (uint32_t)BuildingAllocate(c->allocation,
        *c->allocation->currentPlayer, Booth, cx, cy, 0, 0);
    image = s->groups[ImageGroupBooth].firstImage;
    s->buildings[booth].venueHasPlaza = 0;
    s->buildings[booth].venueGridOffset = tile;
    MapPlaceSurfaceSquare(s, (uint16_t)booth, cx, cy, 1, 1, image, TerrainFlagBuilding);
    (void)MapBuildingUndoCapture(s->undo, (int32_t)booth);
    s->buildings[first].nextPartBuildingId = (int16_t)second;
    s->buildings[second].prevPartBuildingId = (int16_t)first;
    s->buildings[second].nextPartBuildingId = (int16_t)booth;
    s->buildings[booth].prevPartBuildingId = (int16_t)second;
    PublishPlaza(c, tile, EntertainmentBandstand, (uint16_t)first);
    return 1;
}

uint32_t EntertainmentBuildPavilion(
    const EntertainmentConstructionContext *c,
    uint32_t preview, int32_t x, int32_t y)
{
    MapSurfaceContext *const s = c->allocation->surface;
    uint32_t width = (uint32_t)s->map->width, height, tile, rotation;
    uint32_t pavilion, booth, first, second, image, owner;
    int32_t px, py, bx, by, cx, cy, firstImage, secondImage, sx, sy;

    if (x >= (int32_t)width) x = (int32_t)(width - 1u);
    height = (uint32_t)s->map->height;
    if (y >= (int32_t)height) y = (int32_t)(height - 1u);
    tile = (uint32_t)s->map->origin + (uint32_t)y * 228u + (uint32_t)x;
    FillRoadGrid(c, x, y, EntertainmentPavilion);
    if (EntertainmentSiteValid(c, EntertainmentPavilion) == 0)
        return 0;
    if (EntertainmentSelectSlot(c, x, y, &px, &py,
            EntertainmentPavilion, EntertainmentPavilion) ==
        UINT32_MAX) return 0;
    rotation = EntertainmentSelectSlot(c, x, y, &bx, &by,
        EntertainmentPavilion, EntertainmentBandstand);
    if (rotation == UINT32_MAX) return 0;
    if (EntertainmentSelectSlot(c, x, y, &cx, &cy,
            EntertainmentPavilion, EntertainmentBooth) ==
        UINT32_MAX) return 0;
    if (preview != 0) return 1;
    RestorePreview(c);
    owner = *c->allocation->currentPlayer;
    *c->placedCount = 1;
    pavilion = (uint32_t)BuildingAllocate(c->allocation, owner, Pavilion,
        px, py, 0, 0);
    image = s->groups[ImageGroupPavilion].firstImage;
    s->buildings[pavilion].venueHasPlaza = 1;
    s->buildings[pavilion].venueGridOffset = tile;
    MapPlaceSurfaceSquare(s, (uint16_t)pavilion, px, py, 2, 2, image, TerrainFlagBuilding);
    (void)MapBuildingUndoCapture(s->undo, (int32_t)pavilion);
    booth = (uint32_t)BuildingAllocate(c->allocation,
        *c->allocation->currentPlayer, Booth, cx, cy, 0, 0);
    image = s->groups[ImageGroupBooth].firstImage;
    s->buildings[booth].venueHasPlaza = 0;
    s->buildings[booth].venueGridOffset = tile;
    MapPlaceSurfaceSquare(s, (uint16_t)booth, cx, cy, 1, 1, image, TerrainFlagBuilding);
    (void)MapBuildingUndoCapture(s->undo, (int32_t)booth);
    VenueOrientationImages(*s->orientation, &s->groups[ImageGroupVenueRoad].firstImage,
        (int32_t)rotation, &firstImage, &secondImage);
    first = (uint32_t)BuildingAllocate(c->allocation,
        *c->allocation->currentPlayer, Bandstand, bx, by, 0, 0);
    s->buildings[first].venueHasPlaza = 0;
    s->buildings[first].venueOrientation = (int32_t)rotation;
    s->buildings[first].venueGridOffset = tile;
    MapPlaceSurfaceSquare(s, (uint16_t)first, bx, by,
        1, 1, (uint32_t)firstImage, TerrainFlagBuilding);
    (void)MapBuildingUndoCapture(s->undo, (int32_t)first);
    sx = Add32(bx, rotation != 0 ? 1u : 0u);
    sy = Add32(by, rotation != 0 ? 0u : 1u);
    second = (uint32_t)BuildingAllocate(c->allocation,
        *c->allocation->currentPlayer, Bandstand, sx, sy, 0, 0);
    MapPlaceSurfaceSquare(s, (uint16_t)second, sx, sy,
        1, 1, (uint32_t)secondImage, TerrainFlagBuilding);
    s->buildings[second].venueHasPlaza = 0;
    s->buildings[second].venueGridOffset = tile;
    s->buildings[first].venueOrientation = (int32_t)rotation;
    s->buildings[booth].venueOrientation = (int32_t)rotation;
    s->buildings[pavilion].venueOrientation = (int32_t)rotation;
    (void)MapBuildingUndoCapture(s->undo, (int32_t)second);
    s->buildings[pavilion].nextPartBuildingId = (int16_t)booth;
    s->buildings[booth].prevPartBuildingId = (int16_t)pavilion;
    s->buildings[booth].nextPartBuildingId = (int16_t)first;
    s->buildings[first].prevPartBuildingId = (int16_t)booth;
    s->buildings[first].nextPartBuildingId = (int16_t)second;
    s->buildings[second].prevPartBuildingId = (int16_t)first;
    PublishPlaza(c, tile, EntertainmentPavilion, (uint16_t)pavilion);
    return 1;
}

uint32_t EntertainmentBuildFestivalSquare(
    const EntertainmentConstructionContext *c,
    uint32_t preview, int32_t x, int32_t y)
{
    MapSurfaceContext *const s = c->allocation->surface;
    CityRecord *city = &c->players[*c->allocation->currentPlayer];
    uint32_t width, height, tile, id;

    if (city->festivalSquareX != UINT32_MAX &&
        city->festivalSquareY != UINT32_MAX) return 0;
    if (EntertainmentSiteValid(c,
            EntertainmentFestivalSquare) == 0) return 0;
    if (preview != 0) return 1;
    RestorePreview(c);
    width = (uint32_t)s->map->width;
    if (x >= (int32_t)width) x = (int32_t)(width - 1u);
    height = (uint32_t)s->map->height;
    if (y >= (int32_t)height) y = (int32_t)(height - 1u);
    tile = (uint32_t)s->map->origin + (uint32_t)y * 228u;
    *c->placedCount = 1;
    city = &c->players[*c->allocation->currentPlayer];
    city->festivalSquareX = (uint32_t)x;
    tile += (uint32_t)x;
    city->festivalSquareY = (uint32_t)y;
    FillRoadGrid(c, x, y, EntertainmentFestivalSquare);
    id = (uint32_t)BuildingAllocate(c->allocation,
        *c->allocation->currentPlayer, FestivalSquare, x, y, 0, 0);
    (void)MapBuildingUndoCapture(s->undo, (int32_t)id);
    s->buildings[id].venueGridOffset = tile;
    s->buildings[id].venueHasPlaza = 1;
    PublishPlaza(c, tile, EntertainmentFestivalSquare, (uint16_t)id);
    c->players[*c->allocation->currentPlayer].festivalSquarePlaced = 1;
    return 1;
}
