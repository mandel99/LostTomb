#pragma once

#include "building/VenueImages.h"
#include <stdbool.h>
#include <stdint.h>

enum { ConstructionVenueGridCells = 25 };

bool ConstructionVenueIsCrossing(const uint32_t *terrain,
    int32_t mapGridStart, int32_t x, int32_t y,
    int32_t originX, int32_t originY, int32_t size);

bool ConstructionVenueFreeSpots(
    const uint32_t occupancy[ConstructionVenueGridCells],
    int32_t extent, int32_t rows, int32_t columns,
    uint32_t *count, int32_t *locations);
void ConstructionVenueFillRoadGrid(
    uint32_t occupancy[ConstructionVenueGridCells],
    const uint32_t *terrain, int32_t mapGridStart,
    int32_t x, int32_t y, int32_t buildingType);
