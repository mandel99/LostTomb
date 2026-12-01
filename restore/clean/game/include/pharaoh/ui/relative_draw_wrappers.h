#ifndef PHARAOH_UI_RELATIVE_DRAW_WRAPPERS_H
#define PHARAOH_UI_RELATIVE_DRAW_WRAPPERS_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/ui/bitmap_font.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/panel_blocks.h"
#include "pharaoh/ui/sidebar_background.h"
#include "pharaoh/rendering/city_render.h"
#include "pharaoh/ui/menu_screens.h"
#include "pharaoh/rendering/image_draw.h"

typedef struct PharaohRelativeDrawBindings {
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *draw_state;
    PharaohTextSelection *selection;
    char *scratch_text;
    const PharaohBitmapTextCenteredNativeContext *centered;
    const PharaohBitmapFont *(*select_font)(int32_t font_id); /* adapter: native font table */
} PharaohRelativeDrawBindings;
typedef struct PharaohCityRedrawBindings {
    const PharaohSidebarBackgroundState *sidebar;
    const PharaohSidebarBackgroundOperations *sidebar_ops;
    PharaohCityRenderContext *city;
    const uint8_t *redraw_request; /* 0x00E38DCA */
    int32_t *overlay_state; /* 0x00F53F30 */
    void (*redraw_overlay)(void); /* 0x005208F0 */
} PharaohCityRedrawBindings;
typedef struct PharaohLogoRedrawBindings {
    uint16_t *const *pixels;
    const uint32_t *width, *height;
    PharaohImageDrawContext *drawing;
    const int32_t *image; /* 0x00F55C24 */
    const int32_t *x; /* 0x00E38DA8 */
    const int32_t *y; /* 0x00E38DA4 */
    int32_t *timer; /* 0x00F53F28 */
} PharaohLogoRedrawBindings;
typedef struct PharaohNetworkHintBindings {
    const int32_t *enabled; /* 0x00F53F68 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *font_id; /* 0x00F56F8C */
    const PharaohPanelBlocksContext *panel;
    const PharaohBitmapTextCenteredNativeContext *text;
    const uint8_t *label; /* 0x005F8F28 */
} PharaohNetworkHintBindings;

/* 0x004CD1F0 */
void pharaoh_bitmap_draw_relative_selection(const PharaohRelativeDrawBindings *c,int32_t group,int32_t entry,const int16_t rect[2],int32_t font_id,uint16_t color,int32_t dx,int32_t dy);
/* 0x004CD340 */
void pharaoh_bitmap_draw_relative_year(const PharaohRelativeDrawBindings *c,int32_t mode,int32_t year,const int16_t rect[2],int32_t font_id,uint16_t color,int32_t dx,int32_t dy);
/* 0x004CD390 */
void pharaoh_bitmap_draw_relative_text(const PharaohRelativeDrawBindings *c,const uint8_t *text,const int16_t rect[2],int32_t font_id,uint16_t color,int32_t dx,int32_t dy);
/* 0x004CD2E0 */
void pharaoh_bitmap_draw_relative_number_centered(const PharaohRelativeDrawBindings *c,int32_t value,char prefix,const char *suffix,const int16_t rect[3],int32_t font_id,uint16_t color,int32_t dx,int32_t dy);
/* 0x005208C0 */
void pharaoh_city_draw_with_overlay(const PharaohCityRedrawBindings *c);
/* 0x00520B60 */
void pharaoh_logo_draw_and_reset_timer(const PharaohLogoRedrawBindings *c);
/* 0x00536620 */
void pharaoh_network_draw_hint(const PharaohNetworkHintBindings *c);
#endif
