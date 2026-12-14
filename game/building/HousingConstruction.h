#pragma once

#include "building/Allocation.h"
#include "building/ConstructionBasicWarnings.h"
#include "building/HousingWarnings.h"
#include "scenario/SceneRouting.h"

typedef struct HousingConstructionContext {
    BuildingAllocationContext *allocation;
    const ConstructionBasicWarnings *foodWarnings;
    const HousingWarningContext *housingWarnings;
    SceneRouting *routing;
    const uint32_t *houseImage;    /* 0x00F5653C, group first image */
    uint32_t *placedCount;         /* 0x00BC971C, shared with all builders */
    uint8_t *mapChanged;           /* 0x00E38DCA */
} HousingConstructionContext;

/* Complete native00474130. Normal native result is void; checked C status
 * propagates the genuine food-query IDIV fault before later side effects.
 * Surface scanX/scanY/currentTile share BC9764/60/68 with all children;
 * allocator, undo, warnings and routing must borrow the same live world. */
PercentageScaleStatus ConstructionBuildHousingRectangle(
    const HousingConstructionContext *, uint32_t preview,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
