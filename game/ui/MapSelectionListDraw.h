#pragma once

#include <stdint.h>

#include "ui/CustomMapSelection.h"

typedef struct MapSelectionListDrawOperations {
    void *userData;
    void (*innerPanel)(void *, int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks); /* 0x00536A30 */
    void (*drawText)(void *, const char *text, int32_t x, int32_t y, int32_t color, int32_t flags); /* 0x004CC770 */
    void (*drawBorder)(void *, int32_t style, const NativeGenericButton *button,
        int32_t selected, int32_t dx, int32_t dy);                                   /* 0x004CD1A0 */
    void (*drawCentered)(void *, int32_t group, int32_t text, const NativeGenericButton *button,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                        /* 0x004CD240 */
    void (*drawWrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t color, int32_t flags);                                               /* 0x004CCFD0 */
} MapSelectionListDrawOperations;

typedef struct MapSelectionListDrawContext {
    /* count +8, mode 0x00704DB0, first 0x00704DB8, selected 0x00704DBC */
    const CustomMapSelectionState *state;   /* 0x00704C00 */
    const MapSelectionNativeButtonLayout *layout; /* 0x0057CC30 */
    const int32_t *focusRow;                      /* 0x007056C8, 1-based, 0 none */
    const int32_t *toggleFocus;                   /* 0x007056C4 */
    const int32_t *originX;                       /* 0x00E38DA8 */
    const int32_t *originY;                       /* 0x00E38DA4 */
    const int32_t *font;                           /* 0x00F56F8C */
    const int32_t *colorNormal;                   /* 0x00F56F94 */
    const int32_t *colorSelected;                 /* 0x00F56F9C */
    const int32_t *colorCampaign;                 /* 0x00F56FA4 */
} MapSelectionListDrawContext;

/* Complete typed C translation of Pharaoh.exe 0x0041F220: the map/save list
   panel (13 rows in campaign mode, 15 otherwise) with highlighted focus or
   selection, and in campaign mode the two list buttons (texts 0x126:0x26/0x27),
   the empty-list note 0x126:0x28 and the kind toggle. The two native calls to
   the empty 0x0051F780 are omitted. */
void MapSelectionListDraw(const MapSelectionListDrawContext *c,
    const MapSelectionListDrawOperations *o);
