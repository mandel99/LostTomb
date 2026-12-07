#ifndef PHARAOH_COMMERCE_EMPIRE_IMAGES_H
#define PHARAOH_COMMERCE_EMPIRE_IMAGES_H

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/assets/sprite_libraries.h"

typedef struct PharaohEmpireImagesContext {
    PharaohEmpireObjectRecord *objects; /* 0x0077F748 */ /* 200 records */
    /* The native compares only this WORD with rank ten. */
    const int16_t *scenario_rank; /* 0x00784B62 */
    const PharaohEmpireCityImageCatalog *catalog;
    const int32_t *default_image_base; /* 0x00F56A0C */ /* native group459 */
    const int32_t *default_image_limit; /* 0x00F56A14 */ /* native group460 */
    const PharaohSpriteImageRecord *images; /* 0x010D69F8 */
    const int32_t *image_count; /* 0x0126517C */
} PharaohEmpireImagesContext;

void pharaoh_empire_refresh_object_images(const PharaohEmpireImagesContext *c);
void pharaoh_empire_refresh_city_image_dimensions(const PharaohEmpireImagesContext *c);

#endif
