#pragma once

#include "commerce/EmpireQueries.h"
#include "assets/SpriteLibraries.h"

typedef struct EmpireImagesContext {
    EmpireObjectRecord *objects; /* 0x0077F748 */ /* 200 records */
    /* The native compares only this WORD with rank ten. */
    const int16_t *scenarioRank; /* 0x00784B62 */
    const EmpireCityImageCatalog *catalog;
    const int32_t *defaultImageBase; /* 0x00F56A0C */ /* native group459 */
    const int32_t *defaultImageLimit; /* 0x00F56A14 */ /* native group460 */
    const SpriteImageRecordContext *images; /* 0x010D69F8 */
    const int32_t *imageCount; /* 0x0126517C */
} EmpireImagesContext;

void EmpireRefreshObjectImages(const EmpireImagesContext *c);
void EmpireRefreshCityImageDimensions(const EmpireImagesContext *c);
