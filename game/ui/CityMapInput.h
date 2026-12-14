#pragma once
#include "monuments/PyramidPreview.h"
#include "runtime/CityView.h"

typedef struct CityMapInputContext {
    const CityViewState *view;
    const CityProjectionLookup *projection; /* 0x0070E40C */
    CityPixelHit *hit; /* [scratch] only the stubbed grid lookup receives it */
    const int32_t *mouseX; /* 0x00E38E34 */
    const int32_t *mouseY; /* 0x00E38E30 */
    int32_t *mapX; /* 0x00BCA2C8 */
    int32_t *mapY; /* 0x00BCA2CC */
    const uint8_t *selectionLocked; /* 0x00605A5C */
    const int32_t *constructionTool; /* 0x006059E8 */
    const PyramidPreviewContext *preview;
} CityMapInputContext;

/* Complete00405F60/00405F80. Shared map origin, selection and anchor fields
   are borrowed directly. Actual view/projection and preview pools required. */
void PyramidPreviewUpdate(const CityMapInputContext *);
void CityViewMouseSelect(const CityMapInputContext *);
