#ifndef PHARAOH_UI_DIALOG_CONTROLS_LIVE_H
#define PHARAOH_UI_DIALOG_CONTROLS_LIVE_H
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/bitmap_font.h"
#include "pharaoh/ui/message_dialog_live.h"
#include "pharaoh/ui/rich_text.h"

typedef struct PharaohDialogPageControls {
    int16_t type, subtype;
    uint8_t reserved_04[6];
    int16_t width, height;
    uint8_t reserved_0e[66];
} PharaohDialogPageControls;
_Static_assert(sizeof(PharaohDialogPageControls)==80,"native page stride");
_Static_assert(offsetof(PharaohDialogPageControls,width)==10,"native page width");
_Static_assert(offsetof(PharaohDialogPageControls,height)==12,"native page height");

typedef struct PharaohDialogControlsLive {
    const int32_t *category; /* D3A6E8 */
    const uint16_t *special_flag; /* D3B186 */
    const int32_t *video; /* D3B180 */
    uint8_t *draw_active; /* E38DC9 */
    uint8_t *force_refresh; /* E38DC8 */
    const uint8_t *close_requested; /* E38DF8 */
    uint8_t *redraw; /* E38DCA */
    int32_t *focus; /* 7056C8 */
    int32_t *page; /* D3B124 */
    int32_t *history_count; /* D3AAE0 */
    int32_t *history_page; /* D3AE04 */
    int32_t *history_scroll; /* D3AAE4 */
    int32_t *scroll; /* D3B130 */
    int32_t *drag; /* D3B138 */
    int32_t *link_state; /* D3B12C */
    const int32_t *show_scroll; /* D3B134 */
    const int32_t *x,*y; /* D3B160,D3B15C */
    const int32_t *panel_x,*panel_y; /* D3B154,D3B150 */
    const int32_t *panel_w,*panel_h; /* D3B14C,D3B148 */
    const int32_t *font_id; /* F56F8C */
    const PharaohDialogPageControls *pages; /* E209B8 */
    PharaohImageButtonRecord *category_buttons[8]; /* 5C7E48,5C7EC0,5C7F88,5C7FB0,5C7F38,5C7EE8,5C7FD8,5C8050 */
    PharaohImageButtonRecord *back,*dismiss,*up,*down,*extra; /* 5C7DA8,5C7DD0,5C7DF8,5C7E20,5C7E70 */
    PharaohImageButtonDrawState *draw;
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *text;
    PharaohTextSelection *selection;
    const PharaohMessageDialogLiveCloseContext *close;
    PharaohRichTextState *rich;
    void *user;
    /* Live adapters for existing normalized owners; must synchronize shared state on each call. */
    int32_t (*image_mouse)(void *,int32_t,int32_t,PharaohImageButtonRecord *,int32_t); /* 425990 */
    void (*tooltip)(void *,int32_t,int32_t,const PharaohImageButtonRecord *,int32_t,int32_t); /* 425BC0 */
    int32_t (*special_focus)(void *,int32_t,int32_t,int32_t); /* 426450, table 5E02C0 */
    int32_t (*special_mouse)(void *,int32_t,int32_t,int32_t); /* 4261D0, same table */
    void (*special_draw)(void *); /* 4C5CE0 */
    int32_t (*scrollbar)(void *); /* 4C7DB0 */
    int32_t (*link_hit)(void *); /* 4C7F70 */
} PharaohDialogControlsLive;
void pharaoh_message_dialog_draw_controls_live(const PharaohDialogControlsLive *c); /* 004C7340 */
void pharaoh_message_dialog_handle_controls_live(const PharaohDialogControlsLive *c); /* 004C7770 */
#endif
