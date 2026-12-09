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
    const int32_t *category; /* 0x00D3A6E8 */
    const uint16_t *special_flag; /* 0x00D3B186 */
    const int32_t *video; /* 0x00D3B180 */
    uint8_t *draw_active; /* 0x00E38DC9 */
    uint8_t *force_refresh; /* 0x00E38DC8 */
    const uint8_t *close_requested; /* 0x00E38DF8 */
    uint8_t *redraw; /* 0x00E38DCA */
    int32_t *focus; /* 0x007056C8 */
    int32_t *page; /* 0x00D3B124 */
    int32_t *history_count; /* 0x00D3AAE0 */
    int32_t *history_page; /* 0x00D3AE04 */
    int32_t *history_scroll; /* 0x00D3AAE4 */
    int32_t *scroll; /* 0x00D3B130 */
    int32_t *drag; /* 0x00D3B138 */
    int32_t *link_state; /* 0x00D3B12C */
    const int32_t *show_scroll; /* 0x00D3B134 */
    const int32_t *x,*y; /* 0x00D3B160, 0x00D3B15C */
    const int32_t *panel_x,*panel_y; /* 0x00D3B154, 0x00D3B150 */
    const int32_t *panel_w,*panel_h; /* 0x00D3B14C, 0x00D3B148 */
    const int32_t *font_id; /* 0x00F56F8C */
    const PharaohDialogPageControls *pages; /* 0x00E209B8 */
    PharaohImageButtonRecord *category_buttons[8]; /* 0x005C7E48, 0x005C7EC0, 0x005C7F88, 0x005C7FB0, 0x005C7F38, 0x005C7EE8, 0x005C7FD8, 0x005C8050 */
    PharaohImageButtonRecord *back,*dismiss,*up,*down,*extra; /* 0x005C7DA8, 0x005C7DD0, 0x005C7DF8, 0x005C7E20, 0x005C7E70 */
    PharaohImageButtonDrawState *draw;
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *text;
    PharaohTextSelection *selection;
    const PharaohMessageDialogLiveCloseContext *close;
    PharaohRichTextState *rich;
    void *user;
    /* Live adapters for existing normalized owners; must synchronize shared state on each call. */
    int32_t (*image_mouse)(void *,int32_t,int32_t,PharaohImageButtonRecord *,int32_t); /* 0x00425990 */
    void (*tooltip)(void *,int32_t,int32_t,const PharaohImageButtonRecord *,int32_t,int32_t); /* 0x00425BC0 */
    int32_t (*special_focus)(void *,int32_t,int32_t,int32_t); /* 0x00426450, table 5E02C0 */
    int32_t (*special_mouse)(void *,int32_t,int32_t,int32_t); /* 0x004261D0, same table */
    void (*special_draw)(void *); /* 0x004C5CE0 */
    int32_t (*scrollbar)(void *); /* 0x004C7DB0 */
    int32_t (*link_hit)(void *); /* 0x004C7F70 */
} PharaohDialogControlsLive;
void pharaoh_message_dialog_draw_controls_live(const PharaohDialogControlsLive *c); /* 004C7340 */

/* The message dialog's line scroll, back and go-to buttons. */
typedef struct PharaohDialogButtonActions {
    int32_t button_parameter;       /* 0x00D3B198 */
    int32_t *scroll;                /* 0x00D3B130 */
    const int32_t *scroll_maximum;  /* 0x00D3B134 */
    int32_t *page;                  /* 0x00D3B124 */
    int32_t *history_count;         /* 0x00D3AAE0 */
    const int32_t *history_page;    /* 0x00D3AE04, entry count-1 */
    const int32_t *history_scroll;  /* 0x00D3AAE4, entry count-1 */
    int32_t *drag;                  /* 0x00D3B138 */
    int32_t *link_state;            /* 0x00D3B12C */
    const uint8_t *pages;           /* 0x00E209B8, 0x50-byte page records */
    const uint8_t *messages;        /* 0x00E95228, 0x30-byte city messages */
    int32_t current_message;        /* 0x00E951E4 */
    uint8_t *current_window;        /* 0x00E38DDA */
    uint8_t *redraw;                /* 0x00E38DCA */
    void *user_data;
    void (*reset_links)(void *);                        /* 0x004C8040 */
    int32_t (*problem_tile)(void *, int32_t group);     /* 0x004B80B0 */
    void (*focus_tile)(void *, int32_t grid_offset);    /* 0x00430CD0 */
} PharaohDialogButtonActions;
void pharaoh_message_dialog_scroll_line(const PharaohDialogButtonActions *c); /* 0x004C7E90 */
void pharaoh_message_dialog_back(const PharaohDialogButtonActions *c);        /* 0x004C7EE0 */
void pharaoh_message_dialog_go_to(const PharaohDialogButtonActions *c);       /* 0x004E2380 */
void pharaoh_message_dialog_handle_controls_live(const PharaohDialogControlsLive *c); /* 004C7770 */
#endif
