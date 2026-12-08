#ifndef PHARAOH_UI_PROFILE_DRAW_LIVE_H
#define PHARAOH_UI_PROFILE_DRAW_LIVE_H
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/menu_screens.h"
#include "pharaoh/ui/bitmap_font.h"

typedef struct PharaohProfileDrawLive {
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *focused; /* 0x007056C8 */
    const int32_t *font_normal; /* 0x00F56F8C */
    const int32_t *font_alt; /* 0x00F56F94 */
    const int32_t *font_white; /* 0x00F56F9C */
    const int32_t *font_title; /* 0x00F56FB4 */
    const int32_t *first; /* 0x00EADFC8 */
    const int32_t *count; /* 0x00EADFB0 */
    const int32_t *selected; /* 0x00EADFCC */
    const int32_t *const *offsets; /* 0x00EADFAC */
    const char *const *strings; /* 0x00EADFB8 */
    const uint8_t *row_buttons; /* 0x005F7F28: 12 records, stride 1C */
    const uint8_t *action_buttons; /* 0x005F8078: 4 records, stride 1C */
    const PharaohMenuRenderer *menu;
    void (*draw_name_rect)(void *,const char *,const PharaohMenuRect *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD390 */
    void *user_data;
    const uint8_t *redraw; /* 0x00E38DCA */
    uint8_t *ui_redraw; /* 0x00E38DC9 */
    uint16_t *const *screen_pixels; /* 0x00E92E18 */
    const uint32_t *screen_width; /* 0x00E38DB0 */
    const uint32_t *screen_height; /* 0x00E38DAC */
    const int32_t *background_image; /* 0x00F55C9C */
    const int32_t *scrollbar_base; /* 0x00F56494 */
    PharaohImageDrawContext *image;
    const PharaohPanelFrameNativeContext *panel,*inner;
    PharaohImageButtonRecord *image_buttons; /* 0x005F7EE0 */
    PharaohImageButtonDrawState *button_state;
    const PharaohBitmapTextCatalogCenteredNativeContext *catalog;
    const PharaohBitmapFont *(*resolve_font)(void *,int32_t);
} PharaohProfileDrawLive;
void pharaoh_ui_profile_rows_draw_live(const PharaohProfileDrawLive *); /* 00516720 */
void pharaoh_ui_profile_screen_draw_live(const PharaohProfileDrawLive *); /* 00516630 */
#endif
