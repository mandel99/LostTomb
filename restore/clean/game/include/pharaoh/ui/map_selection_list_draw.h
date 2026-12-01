#ifndef PHARAOH_UI_MAP_SELECTION_LIST_DRAW_H
#define PHARAOH_UI_MAP_SELECTION_LIST_DRAW_H

#include <stdint.h>

#include "pharaoh/ui/custom_map_selection.h"

typedef struct PharaohMapSelectionListDrawOperations {
    void *user_data;
    void (*inner_panel)(void *, int32_t x, int32_t y, int32_t width_blocks, int32_t height_blocks); /* 0x00536A30 */
    void (*draw_text)(void *, const char *text, int32_t x, int32_t y, int32_t color, int32_t flags); /* 0x004CC770 */
    void (*draw_border)(void *, int32_t style, const PharaohNativeGenericButton *button,
        int32_t selected, int32_t dx, int32_t dy);                                   /* 0x004CD1A0 */
    void (*draw_centered)(void *, int32_t group, int32_t text, const PharaohNativeGenericButton *button,
        int32_t font, int32_t color, int32_t dx, int32_t dy);                        /* 0x004CD240 */
    void (*draw_wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t color, int32_t flags);                                               /* 0x004CCFD0 */
} PharaohMapSelectionListDrawOperations;

typedef struct PharaohMapSelectionListDrawContext {
    const PharaohCustomMapSelectionState *state;   /* 0x00704C00: count +8, mode 0x00704DB0,
                                                      first 0x00704DB8, selected 0x00704DBC */
    const PharaohMapSelectionNativeButtonLayout *layout;
    const int32_t *focus_row;                      /* 0x007056C8, 1-based, 0 none */
    const int32_t *toggle_focus;                   /* 0x007056C4 */
    const int32_t *origin_x;                       /* 0x00E38DA8 */
    const int32_t *origin_y;                       /* 0x00E38DA4 */
    const int32_t *font;                           /* 0x00F56F8C */
    const int32_t *color_normal;                   /* 0x00F56F94 */
    const int32_t *color_selected;                 /* 0x00F56F9C */
    const int32_t *color_campaign;                 /* 0x00F56FA4 */
} PharaohMapSelectionListDrawContext;

/* Complete typed C translation of Pharaoh.exe 0x0041F220: the map/save list
   panel (13 rows in campaign mode, 15 otherwise) with highlighted focus or
   selection, and in campaign mode the two list buttons (texts 0x126:0x26/0x27),
   the empty-list note 0x126:0x28 and the kind toggle. The two native calls to
   the empty 0x0051F780 are omitted. */
void pharaoh_map_selection_list_draw(const PharaohMapSelectionListDrawContext *c,
    const PharaohMapSelectionListDrawOperations *o);

#endif
