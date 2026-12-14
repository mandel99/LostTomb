#pragma once

#include "assets/SpriteLibraries.h"
#include "building/TypeQueries.h"
#include "rendering/ImageDraw.h"

typedef struct TempleAnnexPart {
    int32_t onRoad;
    int32_t size;
    int32_t dy;
    int32_t dx;
} TempleAnnexPart;

typedef struct TempleAnnexDrawContext {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const TempleAnnexPart *parts; /* 0x005DF810 */
    const int32_t *orientationParts; /* 0x005DF78C, eight rows of four */
    const int32_t *godImageGroups; /* 0x005DF778 */
    const SpriteGroupRecord *groups; /* 0x00F55BB0 */
    ImageDrawContext *draw;
    int32_t mapOrientation; /* 0x00BCA2E0 */
    int32_t statueImageFirst; /* 0x00F56AFC */
    uint16_t *tint; /* 0x0070E120 */
    void *userData;
    int32_t (*godWithStatus)(void *userData,int32_t status); /* 0x004C53D0 */
    void (*projectTile)(void *userData,int32_t x,int32_t y, /* 0x004F0BA0 */
        int32_t *pixelX,int32_t *pixelY);
} TempleAnnexDrawContext;

void TempleComplexDrawAnnex(
    TempleAnnexDrawContext *context,int32_t buildingId); /*004C0160*/
