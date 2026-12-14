#include "map/SurfaceQueries.h"
#include "map/TerrainFlags.h"
#include "map/GridGeometry.h"

uint8_t MapSweepHasPassed(
    int32_t countdown, int32_t sweepStart, int32_t column)
{
    return countdown > 0 &&
        228 - column < (sweepStart - countdown) / 2;
}

int32_t MapRoadCanalCrossingImage(
    uint32_t unusedGridOffset, int32_t imageOffset)
{
    (void)unusedGridOffset;
    switch (imageOffset) {
    case 0x34: return 0x56;
    case 0x30: return 0x54;
    case 0x36: return 0x57;
    case 0x32: return 0x55;
    default: return imageOffset;
    }
}


static void AreaBounds(const MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius,
    int32_t *left, int32_t *top, int32_t *right, int32_t *bottom)
{
    *left = x - radius;
    *top = y - radius;
    *right = x + size - 1 + radius;
    *bottom = y + size - 1 + radius;
    if (*left < 0) *left = 0;
    if (*top < 0) *top = 0;
    if (*right >= map->width) *right = map->width - 1;
    if (*bottom >= map->height) *bottom = map->height - 1;
}

static int32_t MapAreaTest(const MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    int32_t requireAll, MapAreaCursor *cursor)
{
    int32_t left, top, right, bottom;
    AreaBounds(map, x, y, size, radius, &left, &top, &right, &bottom);
    /* The native keeps this offset in a register; 0x00BC9768 is untouched. */
    int32_t offset = map->origin + top * MapGridWidth + left;
    for ((*cursor->y) = top; (*cursor->y) <= bottom; ++(*cursor->y)) {
        for ((*cursor->x) = left; (*cursor->x) <= right; ++(*cursor->x)) {
            const int32_t present = (map->terrain[offset] & mask) != 0;
            if (present != requireAll) return requireAll ? 0 : 1;
            ++offset;
        }
        offset += MapGridWidth - (right - left + 1);
    }
    return requireAll ? 1 : 0;
}

bool MapPlazaSquareFits(const uint32_t *terrain,
    const uint8_t *propertyFlags, const uint32_t *imageIds,
    int32_t tile)
{
    static const int32_t delta[3] = {1, 228, 229};
    uint32_t score = 0;
    int32_t index;

    for (index = 0; index < 3; ++index) {
        const int32_t neighbour = tile + delta[index];
        const uint32_t flags = terrain[neighbour];
        if ((flags & TerrainFlagRoad) != 0) ++score;
        if ((propertyFlags[neighbour] & 0x80u) == 0) --score;
        if ((flags & TerrainFlagWater) != 0) --score;
        if ((flags & TerrainFlagBuilding) != 0) --score;
        if ((flags & TerrainFlagCanal) != 0) --score;
        if (imageIds[neighbour] != 0) --score;
    }
    return score == 3u;
}

uint8_t MapLastTileIsBuildableForEditor(
    const uint32_t *terrain, const int8_t *heightValues, int32_t lastTile)
{
    if ((terrain[lastTile] & TerrainFlagFloodplain) != 0) return 0;
    if (heightValues[lastTile] > 4) return 1;
    if (heightValues[lastTile] < 1) return 0;
    return (uint8_t)((terrain[lastTile] >> 13) & 1u);
}

int32_t MapRoadCanalFloodplainImage(int32_t imageOffset)
{
    return (int32_t)((uint32_t)imageOffset + 0x15u);
}

int32_t MapTerrainExistsInAreaWith(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor)
{
    return MapAreaTest(map, x, y, size, radius, mask, 0, cursor);
}

int32_t MapTerrainAllInAreaAre(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor)
{
    return MapAreaTest(map, x, y, size, radius, mask, 1, cursor);
}


static int32_t SquareMatches(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, uint32_t mask, int32_t requireMissing)
{
    const int32_t minX = (int32_t)((uint32_t)x + 1u - (uint32_t)size);
    const int32_t maxX = (int32_t)((uint32_t)x + (uint32_t)size - 1u);
    const int32_t minY = (int32_t)((uint32_t)y + 1u - (uint32_t)size);
    const int32_t maxY = (int32_t)((uint32_t)y + (uint32_t)size - 1u);
    uint32_t tile = (uint32_t)map->origin +
        (uint32_t)minY * MapGridWidth + (uint32_t)minX;
    const uint32_t rowStep = (uint32_t)minX - (uint32_t)maxX +
        MapGridWidth - 1u;
    uint32_t row = (uint32_t)minY;

    if (minY > maxY) return 0;
    do {
        uint32_t column = (uint32_t)minX;
        if (minX <= maxX) {
            do {
                if ((int32_t)column >= 0 && (int32_t)row >= 0 &&
                    (int32_t)column < map->width &&
                    (int32_t)row < map->height) {
                    const int32_t missing =
                        (map->terrain[tile] & mask) == 0u;
                    if (missing == requireMissing) return 1;
                }
                ++column;
                ++tile;
            } while ((int32_t)column <= maxX);
        }
        tile += rowStep;
        ++row;
    } while ((int32_t)row <= maxY);
    return 0;
}

int32_t MapTerrainAnyTileInSquareWith(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, uint32_t mask)
{
    return SquareMatches(map, x, y, size, mask, 0);
}

int32_t MapTerrainAnyTileInSquareWithout(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, uint32_t mask)
{
    return SquareMatches(map, x, y, size, mask, 1);
}

int32_t MapTerrainRowHasTwo(
    const MapTerrainView *map, int32_t x, int32_t y, uint32_t mask)
{
    uint32_t count = 0;
    uint32_t column = (uint32_t)x - 1u;
    const uint32_t end = (uint32_t)x + 2u;
    if ((int32_t)column >= (int32_t)end) return 0;
    do {
        if ((int32_t)column >= 0 && (int32_t)column < map->width) {
            const uint32_t tile = (uint32_t)map->origin +
                (uint32_t)y * MapGridWidth + column;
            if ((map->terrain[tile] & mask) != 0u) ++count;
        }
        ++column;
    } while ((int32_t)column < (int32_t)end);
    return count > 1u;
}

int32_t MapTerrainColumnHasTwo(
    const MapTerrainView *map, int32_t x, int32_t y, uint32_t mask)
{
    uint32_t count = 0;
    uint32_t row = (uint32_t)y - 1u;
    const uint32_t end = (uint32_t)y + 2u;
    uint32_t tile = (uint32_t)map->origin +
        row * MapGridWidth + (uint32_t)x;
    if ((int32_t)row >= (int32_t)end) return 0;
    do {
        if ((int32_t)row >= 0 && (int32_t)row < map->height &&
            (map->terrain[tile] & mask) != 0u) {
            ++count;
        }
        ++row;
        tile += MapGridWidth;
    } while ((int32_t)row < (int32_t)end);
    return count > 1u;
}

uint8_t MapSweepMatchesTile(
    int32_t countdown, int32_t sweepStart, int32_t tile)
{
    return countdown > 0 && (sweepStart - countdown) / 2 == 228 - tile;
}

/* Native00482810. Failure retains the last scan coordinates; no invented
 * failure fallback is added to its native entry/exit-marker caller. */
int32_t MapFindFreeTerrain(const MapTerrainView *map,int32_t x,int32_t y,
    int32_t size,int32_t radius,int32_t excluded,MapAreaCursor *cursor)
{
    int32_t left,top,right,bottom;
    AreaBounds(map,x,y,size,radius,&left,&top,&right,&bottom);
    int32_t offset=map->origin+top*228+left; /* register; 0x00BC9768 untouched */
    for((*cursor->y)=top;(*cursor->y)<=bottom;++(*cursor->y)){
        for((*cursor->x)=left;(*cursor->x)<=right;++(*cursor->x)){
            if(offset!=excluded && !map->terrain[offset])return 1;
            ++offset;
        }
        offset+=228-(right-left+1);
    }
    return 0;
}
