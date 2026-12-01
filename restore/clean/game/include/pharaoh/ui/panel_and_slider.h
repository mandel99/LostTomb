#ifndef PHARAOH_UI_PANEL_AND_SLIDER_H
#define PHARAOH_UI_PANEL_AND_SLIDER_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/ui/menu_screens.h"

typedef struct PharaohStripDrawBindings {
    PharaohImageDrawContext *drawing;
    int32_t *x; /* 0x00D3B5E0 */
    int32_t *y; /* 0x00D3B5DC */
    int32_t *image; /* 0x00D3B5C0 */
    const int32_t *base; /* 0x00F56844 */
} PharaohStripDrawBindings;
typedef struct PharaohSliderDrawBindings {
    PharaohImageDrawContext *drawing;
    const int32_t *maximum,*value; /* 0x00D3B134, 0x00D3B130 */
    const int32_t *height_blocks,*width_blocks; /* 0x00D3B148, 0x00D3B14C */
    const int32_t *override_enabled,*override_offset; /* 0x00D3B12C, 0x00D3B128 */
    const int32_t *origin_x,*origin_y; /* 0x00D3B154, 0x00D3B150 */
    const int32_t *base; /* 0x00F56494 */
} PharaohSliderDrawBindings;
typedef struct PharaohDialogPanelBindings {
    const int32_t *origin_x,*origin_y; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *title_font,*body_font; /* 0x00F56F84, 0x00F56F8C */
    const int32_t *selected; /* 0x007056C8 */
    const PharaohPanelFrameNativeContext *panel;
    const PharaohUiTextLayoutContext *text;
    const PharaohInfoLayoutDrawContext *layout;
    const PharaohBitmapTextCatalogWrappedNativeContext *wrapped;
    const PharaohBitmapFont *(*font)(int32_t id);
    uint16_t *const *pixels;
    const uint32_t *width,*height;
} PharaohDialogPanelBindings;
/* 0x00536BA0 */
void pharaoh_ui_draw_horizontal_strip(const PharaohStripDrawBindings *c,int32_t x,int32_t y,int32_t count);
/* 0x004C72B0 */
void pharaoh_ui_draw_slider_thumb(const PharaohSliderDrawBindings *c);
/* 0x005344C0 */
void pharaoh_ui_draw_dialog_header(const PharaohDialogPanelBindings *c,int32_t entry);
/* 0x00534540 */
void pharaoh_ui_draw_message_92(const PharaohDialogPanelBindings *c);
/* 0x005345A0 */
void pharaoh_ui_draw_dialog_option(const PharaohDialogPanelBindings *c);
#endif
