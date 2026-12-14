#pragma once

#include "map/RingTypes.h"

void MapRingGenerateTiles(RingOffsetTables *tables);
void MapRingInitialize(const MapRingInitContext *context);

uint8_t MapRingPointIsOutside(const RingOffsetTables *tables,
    int32_t width,int32_t height,int32_t x,int32_t y,int32_t family,int32_t ring,int32_t point);
