#ifndef PHARAOH_FILE_MENU_DRAW_LIVE_H
#define PHARAOH_FILE_MENU_DRAW_LIVE_H
#include "pharaoh/ui/ui_text_layout.h"
#include <stdint.h>
/* Drawing bridges bind current native font selection and canonical draw state. */
typedef struct PharaohFileMenuDrawContext {
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *screen_height; /* 0x00E38DAC */
    const int32_t *editor_tool; /* 0x00775928 */
    uint8_t *redraw; /* 0x00E38DC9 */
    uint8_t *notice_ticks; /* 0x00D3B1B3 */
    const uint8_t *file_mode; /* 0x00D3B1C0 */
    const int32_t *file_count; /* 0x006057D0 */
    const int32_t *scroll; /* 0x006059F4 */
    const int32_t *const *file_offsets; /* 0x006057CC */
    const char *const *file_names; /* 0x006057D8 */
    const int32_t *highlight; /* 0x007056C8 */
    const int32_t *normal_font; /* 0x00F56F8C */
    const int32_t *title_font; /* 0x00F56FB4 */
    const int32_t *selected_font; /* 0x00F56F9C */
    const int32_t *list_font; /* 0x00F56F94 */
    void *user_data;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00536820 */
    void (*inner_panel)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D65B0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*text)(void *,const char *,int32_t,int32_t,int32_t,uint16_t); /* 0x004CC770: font ID, color */
    void (*buttons)(void *,int32_t,int32_t,void *,int32_t); /* 0x00425730 */
    void (*cursor_reset)(void *); /* 0x004CC540 */
    void (*cursor_draw)(void *,int32_t,int32_t,uint16_t); /* 0x00537140 */
    void (*finish)(void *); /* 0x00532830 */
    void *buttons_a; /* 0x005C79F0 */
    void *buttons_b; /* 0x005C7A80 */
    const char *input_a; /* 0x00E37100 */
    const char *input_b; /* 0x00E37078 */
} PharaohFileMenuDrawContext;
void pharaoh_ui_editor_tool_labels_live(const PharaohFileMenuDrawContext *); /* 0052E6F0 */
void pharaoh_ui_file_list_draw_live(const PharaohFileMenuDrawContext *); /* 00532340 */
void pharaoh_ui_file_list_without_extension_draw_live(const PharaohFileMenuDrawContext *); /* 005325F0 */
typedef struct PharaohKeypadDrawContext {
    const int32_t *active; /* 0x00605978 */
    const int32_t *value; /* 0x0060597C */
    const int32_t *highlight; /* 0x007056C8 */
    const int32_t *font; /* 0x00F56FB4 */
    const int32_t *normal_font; /* 0x00F56F8C */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    /* Native label strings, descending by four bytes. */
    const char *labels[10]; /* 0x005F8A00 0x005F89FC 0x005F89F8 0x005F89F4 0x005F89F0 0x005F89EC 0x005F89E8 0x005F89E4 0x005F89E0 0x005F89DC */
    const char *suffix; /* 0x0057C048 */
    void *user_data;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00536820 */
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CD9D0 */
    void (*rect)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CD680 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*text)(void *,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CC720 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
} PharaohKeypadDrawContext;
void pharaoh_ui_keypad_draw_live(const PharaohKeypadDrawContext *,int32_t x,int32_t y); /* 005309B0 */
typedef struct PharaohEditorStatusDrawContext {
    const int32_t *panel_x; /* 0x00F53F64 */
    const int32_t *tool; /* 0x00605A30 */
    const int32_t *brush; /* 0x00605A34 */
    const int32_t *font; /* 0x00F56F84 */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const uint16_t *scenario_mode; /* 0x00784B94 */
    const uint8_t *scenario_kind; /* 0x00784CB0 */
    const int16_t *event_points; /* six words from 0x00784C60 */
    const int16_t *herd_x; /* 16 words, 0x00784BC0 */
    const int16_t *herd_y; /* 16 words, 0x00784BE0 */
    const int16_t *entry_exit_points; /* four words from 0x00784C8C */
    int32_t *text_width; /* 0x00E20778 */
    const char *suffix; /* 0x0057C048 */
    void *user_data;
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CD9D0 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6860 */
    int32_t (*earthquake_count)(void *); /* 0x0044BD00 */
    void (*noop)(void *); /* 0x0051F780, called twice */
} PharaohEditorStatusDrawContext;
void pharaoh_ui_editor_status_draw_live(const PharaohEditorStatusDrawContext *); /* 00533E70 */
/* Typed views of the original 0x49D8-stride player records. Each field
 * is a separate array view bound by the caller; no duplicate record layout. */
typedef struct PharaohGiftPlayerView {
    const int32_t *savings; /* 0x00EA5CC0, player 0 +0x4450 */
    const int32_t *costs; /* 0x00EA5DE4, three gifts */
    const int32_t *variants; /* 0x00EA5DD8, three gifts */
    const int32_t *selected; /* 0x00EA5DC8 */
} PharaohGiftPlayerView;
typedef struct PharaohGiftDrawContext {
    const int32_t *player_id; /* 0x00EAAC28 */
    const int32_t *panel_x; /* 0x00F53F0C */
    const int32_t *panel_y; /* 0x00F53F08 */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *highlight; /* 0x007056C8 */
    const int32_t *normal_font; /* 0x00F56F9C */
    const int32_t *selected_font; /* 0x00F56FA4 */
    const int32_t *button_font; /* 0x00F56F8C */
    int32_t *text_width; /* 0x00E20778 */
    const PharaohGiftPlayerView *player_views;
    const char *suffix; /* 0x005F89CC */
    void *user_data;
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6860 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
} PharaohGiftDrawContext;
void pharaoh_ui_gift_draw_live(const PharaohGiftDrawContext *); /* 00525720 */
#endif
