#pragma once

#include "map/RotatedBuildings.h"

typedef struct MonumentImagePart {
    int32_t dx,dy,size,kind,gridDelta;
    int32_t viewX[4],viewY[4];
} MonumentImagePart;

typedef struct MonumentImageContext {
    MapSurfaceContext *surface;
    const MonumentImagePart *parts; /* descriptor base; size at +8 */
    const SunTemplePartDefinition *sunParts; /* stride-52 view at 00601DE0, not the base 00601DD8 */
    const int32_t *cityOverlay;
    const int32_t *lastPart;
    uint32_t *idle;
    MapRockVariantContext *rock;
    void *userData;
    uint32_t (*queryImage)(void *userData,int32_t building,uint32_t *flags);
    uint8_t (*workersIdle)(void *userData,int32_t building);
    void *queryUserData; /* NULL retains userData. */
    void *idleUserData; /* NULL retains userData. */
} MonumentImageContext;

void MonumentUpdateImageParts(MonumentImageContext *c,int32_t building); /* 004017A0 */
void LibraryUpdateMap(MonumentImageContext *c,int32_t building); /* 0040DCA0 */
void LighthouseUpdateMap(MonumentImageContext *c,int32_t building); /* 004E69C0 */
void SunTempleUpdateMap(MonumentImageContext *c,int32_t building); /* 00541920 */
void RoyalTombUpdateMap(MonumentImageContext *c,int32_t building); /* 005468D0 */

enum MonumentImageMethod {
    ImageParts, ImageLibrary, ImageLighthouse,
    ImageSunTemple, ImageRoyalTomb
};
BuildingImageBinding MonumentImageBinding(
    enum MonumentImageMethod method,MonumentImageContext *context);

/* The eight receiver contexts follow RotatedMonument order. Other
 * rotation operations and each context's image query remain caller-owned. */
void RotatedBindMonumentImages(RotatedBuildingOperations *ops,
    MonumentImageContext *const contexts[RotatedMonumentCount]);
void RotatedBindSunTempleImage(RotatedBuildingOperations *ops,
    MonumentImageContext *context);
