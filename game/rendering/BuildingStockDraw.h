#pragma once

#include "building/TypeQueries.h"
#include "rendering/ImageDraw.h"

typedef struct BuildingStockDrawContext {
    const BuildingTypeRecord *buildings;
    const SpriteGroupRecord *groups;
    ImageDrawContext *draw;
    const uint32_t *orientation;
} BuildingStockDrawContext;

void BuildingDrawStock(BuildingStockDrawContext *,
    int32_t buildingId,int32_t x,int32_t y);
