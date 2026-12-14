#include "map/TerrainFlags.h"
#include "building/VenueGeometry.h"
#include "building/BuildingTypeIds.h"

enum { MapWidth = 228 };

/* Complete logical-byte C translation of Pharaoh.exe 0x0043F250. */
bool ConstructionVenueIsCrossing(const uint32_t *terrain,
    int32_t mapGridStart, int32_t x, int32_t y,
    int32_t originX, int32_t originY, int32_t size)
{
    static const int32_t directionOffsets[4] = {
        -MapWidth, 1, MapWidth, -1
    };
    int32_t sideLengths[4];
    int32_t side;
    int32_t waterSides = 0;
    int32_t nonzeroWaterSides = 0;
    int32_t lastNonWaterSide = 0;
    const int32_t gridOffset = mapGridStart + y * MapWidth + x;
    if ((terrain[gridOffset] & TerrainFlagRoad) == 0u) return false;

    sideLengths[0] = y - originY;
    sideLengths[1] = size - 1 + originX - x;
    sideLengths[2] = originY - y - 1 + size;
    sideLengths[3] = x - originX;
    for (side = 0; side < 4; ++side) {
        const int32_t step = directionOffsets[side];
        uint32_t allRoad = terrain[gridOffset + step] & TerrainFlagRoad;
        int32_t remaining = sideLengths[side] - 1;
        int32_t scan = gridOffset + step * 2;
        while (remaining > 0) {
            allRoad &= terrain[scan] & TerrainFlagRoad;
            scan += step;
            --remaining;
        }
        if (allRoad != 0u) {
            ++waterSides;
            if (sideLengths[side] != 0) ++nonzeroWaterSides;
        } else {
            lastNonWaterSide = side;
        }
    }
    if (size == 2 && waterSides > 2 && nonzeroWaterSides > 1 &&
        (sideLengths[lastNonWaterSide] == 0 || waterSides == 4))
        return true;
    if (waterSides > 3 && nonzeroWaterSides > 2) return true;
    return size != 5 && waterSides == 3 && nonzeroWaterSides == 3 &&
        sideLengths[lastNonWaterSide] == 0;
}

/* Complete C translation of Pharaoh.exe 0x004405C0. */


/* Complete logical-byte C translation of Pharaoh.exe 0x00441040. */
bool ConstructionVenueFreeSpots(
    const uint32_t occupancy[ConstructionVenueGridCells],
    int32_t extent, int32_t rows, int32_t columns,
    uint32_t *count, int32_t *locations)
{
    const int32_t availableRows = rows > 1 ? extent - rows + 1 : extent;
    const int32_t availableColumns =
        columns > 1 ? extent - columns + 1 : extent;
    uint32_t found = 0;

    if (locations == NULL) return false;
    for (int32_t y = 0; y < availableColumns; ++y) {
        for (int32_t x = 0; x < availableRows; ++x) {
            int empty = 1;
            for (int32_t dy = 0; dy < columns && empty; ++dy) {
                for (int32_t dx = 0; dx < rows; ++dx) {
                    if (occupancy[(x + dx) * 5 + y + dy] != 0u) {
                        empty = 0;
                        break;
                    }
                }
            }
            if (empty) {
                locations[found * 2] = x;
                locations[found * 2 + 1] = y;
                ++found;
            }
        }
    }
    *count = found;
    return true;
}

/* Complete C translation of Pharaoh.exe 0x004413B0. */
void ConstructionVenueFillRoadGrid(
    uint32_t occupancy[ConstructionVenueGridCells],
    const uint32_t *terrain, int32_t mapGridStart,
    int32_t x, int32_t y, int32_t buildingType)
{
    int32_t size;
    if (buildingType == Booth) size = 2;
    else if (buildingType == Bandstand) size = 3;
    else if (buildingType == Pavilion) size = 4;
    else if (buildingType == FestivalSquare) size = 5;
    else size = 1;

    for (int32_t i = 0; i < ConstructionVenueGridCells; ++i)
        occupancy[i] = 0;
    for (int32_t row = 0; row < size; ++row) {
        const int32_t gridRow = mapGridStart + (y + row) * MapWidth;
        for (int32_t column = 0; column < size; ++column) {
            occupancy[column * 5 + row] =
                (terrain[gridRow + x + column] & TerrainFlagRoad) != 0u;
        }
    }
}
