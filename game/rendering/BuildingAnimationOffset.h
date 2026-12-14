#pragma once

#include "assets/SpriteLibraries.h"
#include "building/ModelTypes.h"
#include "building/TypeQueries.h"

typedef struct BuildingAnimationOffsetContext {
    const int16_t *buildingIds; /* 0x00B4E6FC */
    uint8_t *sprites; /* 0x00ADC36C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const SpriteImageRecordContext *images; /* 0x010D69F8 */
    int32_t imageCount; /* 0x0126517C */
    const uint8_t *animationShouldAdvance; /* 0x00605B38 */
    int32_t cheatAllowAll; /* 0x00605A0C */
    void *userData;
    uint8_t (*isFloodplainFarm)(void *,int32_t building); /* 0x00488050 */
    int32_t (*housesWaterInRadius)(void *,int32_t building,int32_t radius); /* 0x0047FD30 */
    int32_t (*isPalace)(void *,int32_t building); /* 0x00459EF0 */
    int32_t (*mainBuilding)(void *,int32_t building); /* 0x00475B50 */
} BuildingAnimationOffsetContext;

int32_t BuildingAnimationOffset(
    BuildingAnimationOffsetContext *context,
    int32_t image,int32_t tile); /*0040F2C0*/
