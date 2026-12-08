#ifndef PHARAOH_UI_TAB_STRIP_DRAW_H
#define PHARAOH_UI_TAB_STRIP_DRAW_H

#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/ui/building_info_draw_live.h"

typedef struct PharaohTabStripContext {
    const PharaohInfoLayoutDrawContext *layout;
    const int32_t *selected_tab;   /* 0x007056C8 */
    const int32_t *panel_x;        /* 0x00F53F0C */
    const int32_t *panel_y;        /* 0x00F53F08 */
    const int32_t *tab_count_gap;  /* 0x00F53F48 */
    const int32_t *origin_x;       /* 0x00E38DA8 */
    const int32_t *origin_y;       /* 0x00E38DA4 */
} PharaohTabStripContext;

/* Native 0x004F7720: one 120x66 tab border at x = panel_x + 120*tab - 40. */
void pharaoh_tab_strip_draw_tab(const PharaohTabStripContext *c, int32_t tab);
/* Native 0x004F7770: tabs 1..4 when 5 - gap is not positive. */
void pharaoh_tab_strip_draw_all(const PharaohTabStripContext *c);

typedef struct PharaohSpriteColumnContext {
    PharaohImageDrawContext *drawing; /* C view of the native blitter state F55BB0 */
    const int32_t *base_image;        /* 0x00F56A04 */
} PharaohSpriteColumnContext;

/* Native 0x004F77E0: base sprite bottom-aligned at (x,y), then length + length/2
   middle sprites (base+1) stepping up one pixel at x+15, then optionally the
   cap sprite (base+2) at x-2 bottom-aligned on the last row. */
void pharaoh_sprite_column_draw(const PharaohSpriteColumnContext *c, int32_t x, int32_t y,
    int32_t length, int32_t cap);

#endif
