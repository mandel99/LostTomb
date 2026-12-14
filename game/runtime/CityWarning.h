#pragma once
#include "city/WarningTypes.h"
#include "runtime/TextLoading.h"
#include "ui/BitmapFont.h"

typedef struct CityWarningContext {
    const uint8_t *enabled;               /* 0x00E38EC1 */
    const uint8_t *constructionEnabled;  /* 0x00E38DDA */
    const uint32_t *editorActive;        /* 0x00605A3C */
    const uint32_t *orientation;          /* 0x00BCA2E0 */
    const uint32_t *time;                 /* 0x00E92E0C */
    uint32_t *state;                      /* 0x00F53F34 */
    uint32_t *redraw;                     /* 0x00E94E20 */
    CityWarning *warnings;         /* 0x00E94E28, 5 records of 0x78 */
    TextSelection *selection;      /* 0x00E20764, current text at +4 */
    /* C font objects for the width callee 004CBF30, which the native
     * passes the font DWORD F56F8C instead. */
    const BitmapFont *font;        /* [scratch] */
    const uint8_t *glyphMap;             /* [scratch] */
    uint32_t *currentGlyph;              /* [scratch] */
} CityWarningContext;
void CityWarningPost(CityWarningContext *c,int32_t message); /*004E2970*/
