#ifndef PHARAOH_UI_PROFILE_DRAW_LIVE_H
#define PHARAOH_UI_PROFILE_DRAW_LIVE_H
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/menu_screens.h"
#include "pharaoh/ui/bitmap_font.h"

typedef struct PharaohProfileDrawLive {
    const int32_t *origin_x,*origin_y; /* E38DA8, E38DA4 */
    const int32_t *focused; /* 7056C8 */
    const int32_t *font_normal,*font_alt,*font_white,*font_title; /* F56F8C,F56F94,F56F9C,F56FB4 */
    const int32_t *first,*count,*selected; /* EADFC8,EADFB0,EADFCC */
    const int32_t *const *offsets; /* EADFAC */
    const char *const *strings; /* EADFB8 */
    const uint8_t *row_buttons; /* 5F7F28: 12 records, stride 1C */
    const uint8_t *action_buttons; /* 5F8078: 4 records, stride 1C */
    const PharaohMenuRenderer *menu;
    void (*draw_name_rect)(void *,const char *,const PharaohMenuRect *,int32_t,int32_t,int32_t,int32_t); /* 4CD390 */
    void *user_data;
    const uint8_t *redraw; /* E38DCA */
    uint8_t *ui_redraw; /* E38DC9 */
    uint16_t *const *screen_pixels; /* E92E18 */
    const uint32_t *screen_width,*screen_height; /* native display dimensions */
    const int32_t *background_image,*scrollbar_base; /* F55C9C,F56494 */
    PharaohImageDrawContext *image;
    const PharaohPanelFrameNativeContext *panel,*inner;
    PharaohImageButtonRecord *image_buttons; /* 5F7EE0 */
    PharaohImageButtonDrawState *button_state;
    const PharaohBitmapTextCatalogCenteredNativeContext *catalog;
    const PharaohBitmapFont *(*resolve_font)(void *,int32_t);
} PharaohProfileDrawLive;
void pharaoh_ui_profile_rows_draw_live(const PharaohProfileDrawLive *); /* 00516720 */
void pharaoh_ui_profile_screen_draw_live(const PharaohProfileDrawLive *); /* 00516630 */
#endif
