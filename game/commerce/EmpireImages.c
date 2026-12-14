#include "commerce/EmpireImages.h"
#include "commerce/EmpireQueries.h"

#include <stddef.h>

_Static_assert(offsetof(EmpireObjectRecord, imageWidth) == 8 &&
    offsetof(EmpireObjectRecord, imageHeight) == 10 &&
    offsetof(EmpireObjectRecord, imageId) == 12 &&
    offsetof(EmpireObjectRecord, imageOffset) == 14 &&
    sizeof(EmpireObjectRecord) == 98, "native empire image fields");

/* Reused MissionLoadClosure00442660, preserving DWORD limit and WORD sum. */
void EmpireRefreshObjectImages(const EmpireImagesContext *c)
{
    int32_t limit = *c->defaultImageLimit;
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        EmpireObjectRecord *const object = &c->objects[i];
        if (object->inUse == 0) continue;
        if (object->kind == EmpireObjectCity) {
            const int32_t image = EmpireObjectCityImage(
                c->objects, i, *c->scenarioRank, c->catalog);
            limit = *c->defaultImageLimit;
            object->imageId = (uint16_t)image;
        } else if (object->kind == EmpireObjectOrnament) {
            const uint16_t image = (uint16_t)(object->imageOffset +
                (uint16_t)*c->defaultImageBase);
            object->imageId = image;
            if ((int32_t)image > limit) object->imageId = (uint16_t)limit;
        }
    }
}

/* Reused Unit00608; native truncates the image to AX before header lookup. */
void EmpireRefreshCityImageDimensions(const EmpireImagesContext *c)
{
    for (int32_t i = 0; i < EmpireObjectCount; ++i) {
        EmpireObjectRecord *const object = &c->objects[i];
        if (object->inUse == 0 || object->kind != EmpireObjectCity) continue;
        const int32_t image = EmpireObjectCityImage(
            c->objects, i, *c->scenarioRank, c->catalog);
        const int32_t count = *c->imageCount;
        object->imageId = (uint16_t)image;
        const uint32_t index = (uint16_t)image;
        const uint32_t selected = (int32_t)index < count ? index : 0;
        object->imageWidth = (uint16_t)c->images[selected].width;
        object->imageHeight = (uint16_t)c->images[selected].height;
    }
}
