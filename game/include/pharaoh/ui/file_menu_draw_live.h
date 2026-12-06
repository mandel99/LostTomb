#ifndef PHARAOH_FILE_MENU_DRAW_LIVE_H
#define PHARAOH_FILE_MENU_DRAW_LIVE_H
#include "pharaoh/ui/ui_text_layout.h"
#include <stdint.h>
/* Drawing bridges bind current native font selection and canonical draw state. */
typedef struct PharaohFileMenuDrawContext {
    const int32_t *origin_x,*origin_y; /* 00E38DA8/00E38DA4 */
    const int32_t *screen_height; /* 00E38DAC */
    const int32_t *editor_tool; /* 00775928 */
    uint8_t *redraw; /* 00E38DC9 */
    uint8_t *notice_ticks; /* 00D3B1B3 */
    const uint8_t *file_mode; /* 00D3B1C0 */
    const int32_t *file_count; /* 006057D0 */
    const int32_t *scroll; /* 006059F4 */
    const int32_t *const *file_offsets; /* 006057CC */
    const char *const *file_names; /* 006057D8 */
    const int32_t *highlight; /* 007056C8 */
    const int32_t *normal_font,*title_font,*selected_font,*list_font; /* F56F8C/B4/9C/94 */
    void *user_data;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 00536820 */
    void (*inner_panel)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 004D65B0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 004D6250 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 004D62F0 */
    void (*text)(void *,const char *,int32_t,int32_t,int32_t,uint16_t); /* 004CC770: font ID, color */
    void (*buttons)(void *,int32_t,int32_t,void *,int32_t); /* 00425730 */
    void (*cursor_reset)(void *); /* 004CC540 */
    void (*cursor_draw)(void *,int32_t,int32_t,uint16_t); /* 00537140 */
    void (*finish)(void *); /* 00532830 */
    void *buttons_a,*buttons_b; /* 005C79F0/005C7A80 */
    const char *input_a,*input_b; /* 00E37100/00E37078 */
} PharaohFileMenuDrawContext;
void pharaoh_ui_editor_tool_labels_live(const PharaohFileMenuDrawContext *); /* 0052E6F0 */
void pharaoh_ui_file_list_draw_live(const PharaohFileMenuDrawContext *); /* 00532340 */
void pharaoh_ui_file_list_without_extension_draw_live(const PharaohFileMenuDrawContext *); /* 005325F0 */
typedef struct PharaohKeypadDrawContext {
    const int32_t *active,*value,*highlight,*font,*normal_font,*origin_x,*origin_y;
    const char *labels[10]; /* 005F8A00 descending by 4, through 005F89DC */
    const char *suffix; /* 0057C048 */
    void *user_data;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t);
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t);
    void (*rect)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t);
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t);
    void (*text)(void *,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t);
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
} PharaohKeypadDrawContext;
void pharaoh_ui_keypad_draw_live(const PharaohKeypadDrawContext *,int32_t x,int32_t y); /* 005309B0 */
typedef struct PharaohEditorStatusDrawContext {
    const int32_t *panel_x,*tool,*brush,*font,*origin_x,*origin_y;
    const uint16_t *scenario_mode; /* 00784B94 */
    const uint8_t *scenario_kind; /* 00784CB0 */
    const int16_t *event_points; /* six words from 00784C60 */
    const int16_t *herd_x,*herd_y; /* 16 words each, 00784BC0/00784BE0 */
    const int16_t *entry_exit_points; /* four words from 00784C8C */
    int32_t *text_width; /* 00E20778 */
    const char *suffix; /* 0057C048 */
    void *user_data;
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t);
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    int32_t (*earthquake_count)(void *);
    void (*noop)(void *); /* 0051F780, called twice */
} PharaohEditorStatusDrawContext;
void pharaoh_ui_editor_status_draw_live(const PharaohEditorStatusDrawContext *); /* 00533E70 */
/* Typed views of the original 0x49D8-stride player records. Each field
 * is a separate array view bound by the caller; no duplicate record layout. */
typedef struct PharaohGiftPlayerView {
    const int32_t *savings,*costs,*variants,*selected;
} PharaohGiftPlayerView;
typedef struct PharaohGiftDrawContext {
    const int32_t *player_id,*panel_x,*panel_y,*origin_x,*origin_y;
    const int32_t *highlight,*normal_font,*selected_font,*button_font;
    int32_t *text_width;
    const PharaohGiftPlayerView *players;
    const char *suffix;
    void *user_data;
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
} PharaohGiftDrawContext;
void pharaoh_ui_gift_draw_live(const PharaohGiftDrawContext *); /* 00525720 */
#endif
