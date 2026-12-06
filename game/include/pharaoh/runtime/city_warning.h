#ifndef PHARAOH_RUNTIME_CITY_WARNING_H
#define PHARAOH_RUNTIME_CITY_WARNING_H
#include "pharaoh/city/warning_types.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/bitmap_font.h"

typedef struct PharaohCityWarningContext {
    const uint8_t *enabled;               /* 0x00E38EC1 */
    const uint8_t *construction_enabled;  /* 0x00E38DDA */
    const uint32_t *editor_active;        /* 0x00605A3C */
    const uint32_t *orientation;          /* 0x00BCA2E0 */
    const uint32_t *time;                 /* 0x00E92E0C */
    uint32_t *state;                      /* 0x00F53F34 */
    uint32_t *redraw;                     /* 0x00E94E20 */
    PharaohCityWarning *warnings;         /* 0x00E94E28, 5 records of 0x78 */
    PharaohTextSelection *selection;      /* 0x00E20764, current text at +4 */
    /* C font objects for the width callee 004CBF30, which the native
     * passes the font DWORD F56F8C instead. */
    const PharaohBitmapFont *font;        /* [scratch] */
    const uint8_t *glyph_map;             /* [scratch] */
    uint32_t *current_glyph;              /* [scratch] */
} PharaohCityWarningContext;
void pharaoh_city_warning_post(PharaohCityWarningContext *c,int32_t message); /*004E2970*/
#endif
