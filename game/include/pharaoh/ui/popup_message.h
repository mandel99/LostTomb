#ifndef PHARAOH_UI_POPUP_MESSAGE_H
#define PHARAOH_UI_POPUP_MESSAGE_H

#include <stdint.h>

#include "pharaoh/ui/image_button_input.h"

/* Bind these to the canonical drawing/input owners named in the comments. */
typedef struct PharaohPopupMessageOperations {
    void *user_data;
    void (*panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                         /* 0x00536820 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);                /* 0x004CCB30 */
    void (*wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);                /* 0x004CCFD0 */
    int32_t (*text_width)(void *, int32_t group, int32_t entry, int32_t font_id); /* 0x004CC6C0 */
    void (*buttons_draw)(void *, int32_t x, int32_t y, PharaohImageButtonRecord *buttons,
        int32_t count);                                                  /* 0x00425730 */
    int32_t (*buttons_mouse)(void *, int32_t x, int32_t y, PharaohImageButtonRecord *buttons,
        int32_t count);                                                  /* 0x00425990 */
} PharaohPopupMessageOperations;

typedef void (*PharaohPopupCloseCallback)(void);

typedef struct PharaohPopupMessageState {
    const int32_t *x, *y;                 /* 0x00705718/0x00705714 */
    const int32_t *text_id;               /* 0x00705710 */
    const int32_t *button_count;          /* 0x00705708 */
    PharaohPopupCloseCallback *on_close;  /* 0x00705704 */
    const uint8_t *return_window;         /* 0x0070570C */
    PharaohImageButtonRecord *buttons;    /* 0x005C8168 */
    const int32_t *font_title, *font_normal; /* 0x00F56FB4/0x00F56F8C */
    const uint8_t *right_went_down;       /* 0x00E38DF8 */
    uint8_t *mouse_handled;               /* 0x00E38DC9 */
    uint8_t *redraw_requested;            /* 0x00E38DCA */
    uint8_t *current_window;              /* 0x00E38DDA */
} PharaohPopupMessageState;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_popup_message_draw_background(const PharaohPopupMessageState *s,
    const PharaohPopupMessageOperations *o);                             /* 0x00425570 */
void pharaoh_popup_message_draw_foreground(const PharaohPopupMessageState *s,
    const PharaohPopupMessageOperations *o);                             /* 0x00425640 */
void pharaoh_popup_message_handle_input(const PharaohPopupMessageState *s,
    const PharaohPopupMessageOperations *o);                             /* 0x00426530 */

#endif
