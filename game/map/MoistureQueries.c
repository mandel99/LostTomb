#include "map/Moisture.h"
#include "map/TerrainFlags.h"
#include "map/GridGeometry.h"

static int MapObjectBlocks(FloodTile *const *objects, int32_t tile)
{
    return objects[tile] != NULL && objects[tile]->isFloodplain == 0;
}

uint8_t MapMoistureFloodObjectsAround(
    FloodTile *const *objects, int32_t tile)
{
    if (MapObjectBlocks(objects, tile - MapGridWidth) &&
        MapObjectBlocks(objects, tile + MapGridWidth)) return 1;
    return MapObjectBlocks(objects, tile - 1) &&
        MapObjectBlocks(objects, tile + 1);
}

uint8_t MapOppositePairHasMask(
    const uint32_t *terrain, int32_t offset, uint32_t mask)
{
    if ((terrain[offset - MapGridWidth] & mask) != 0 &&
        (terrain[offset + MapGridWidth] & mask) != 0) return 1;
    return (terrain[offset - 1] & mask) != 0 &&
        (terrain[offset + 1] & mask) != 0;
}

uint32_t MapMoistureOrWet(const uint32_t *terrain,
    FloodTile *const *objects, const uint8_t *moisture, int32_t tile)
{
    if (((terrain[tile - MapGridWidth] & TerrainFlagWater) != 0 &&
         (terrain[tile + MapGridWidth] & TerrainFlagWater) != 0) ||
        ((terrain[tile - 1] & TerrainFlagWater) != 0 &&
         (terrain[tile + 1] & TerrainFlagWater) != 0) ||
        MapMoistureFloodObjectsAround(objects, tile)) return 100;
    return moisture[tile];
}

uint32_t MapMoistureNeighbourShade(const uint32_t *terrain,
    FloodTile *const *objects, const uint8_t *moisture,
    int32_t tile, int32_t offset)
{
    const int32_t target = (int32_t)((uint32_t)tile + (uint32_t)offset);
    const uint32_t value =
        MapMoistureOrWet(terrain, objects, moisture, target);
    if (MapObjectBlocks(objects, target) ||
        (terrain[target] & TerrainMaskWaterMarshland) != 0) return 100;
    return value < 128u ? value : 0u;
}
