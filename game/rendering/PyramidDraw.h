#pragma once

#include "monuments/PyramidImages.h"
#include "rendering/WalkerDraw.h"

typedef struct PyramidDrawContext {
    BuildingTypeRecord *buildings;
    const int16_t *buildingIds,*walkerIds;
    const uint8_t *random;
    const SpriteGroupRecord *groups;
    ImageDrawContext *draw;
    WalkerDrawContext *walker;
    const PyramidImageData *layout;
    const uint32_t *style,*orientation;
    const int32_t *tileHalfWidth,*tileHalfHeight;
} PyramidDrawContext;

void PyramidDrawPart(PyramidDrawContext *,int32_t image,
    int32_t x,int32_t y,int32_t buildingId);
