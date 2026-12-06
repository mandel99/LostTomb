#ifndef PHARAOH_WARNING_INPUT_LIVE_H
#define PHARAOH_WARNING_INPUT_LIVE_H
#include "pharaoh/ui/warning_scroll_live.h"
#include "pharaoh/ui/generic_button_focus.h"
typedef struct PharaohWarningInputLive {
    const PharaohWarningScrollLive *scroll;
    const int32_t *outer_x,*outer_y,*outer_width,*outer_height;
    PharaohImageButtonRecord *image_buttons[4]; /* 005C7E98, 005C80F0, 005C8118, 005C8140 */
    PharaohGenericButton *list_buttons,*close_button; /* 005C4830,005C4810 */
    int32_t *list_focus,*close_focus;
    const uint8_t *escape_pressed;
    uint8_t *window,*redraw;
    void *user;
    void (*tooltip)(void *,int32_t,int32_t,const PharaohImageButtonRecord *,int32_t,int32_t); /* 00425BC0 canonical binding */
    int32_t (*image_mouse)(void *,int32_t,int32_t,PharaohImageButtonRecord *,int32_t); /* 00425990 canonical binding */
    int32_t (*focus)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t); /* 00426450 canonical binding */
    int32_t (*generic_mouse)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t); /* 004261D0 canonical binding */
} PharaohWarningInputLive;
void pharaoh_warning_window_input_live(const PharaohWarningInputLive *); /* 0x004E1E10 */
#endif
