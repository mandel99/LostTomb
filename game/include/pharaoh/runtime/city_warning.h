#ifndef PHARAOH_RUNTIME_CITY_WARNING_H
#define PHARAOH_RUNTIME_CITY_WARNING_H
#include "pharaoh/city/warning_types.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/bitmap_font.h"

typedef struct PharaohCityWarningContext {
    const uint8_t *enabled,*construction_enabled; /* 0x00E38EC1 0x00E38DDA */
    const uint32_t *editor_active,*orientation,*time; /* 0x00605A3C 0x00BCA2E0 0x00E92E0C */
    uint32_t *state,*redraw; /* 0x00F53F34 0x00E94E20 */
    PharaohCityWarning *warnings; /* 0x00E94E28, 5 records of 0x78 */
    PharaohTextSelection *selection;
    const PharaohBitmapFont *font;
    const uint8_t *glyph_map;
    uint32_t *current_glyph;
} PharaohCityWarningContext;
void pharaoh_city_warning_post(PharaohCityWarningContext *c,int32_t message); /*004E2970*/
#endif
