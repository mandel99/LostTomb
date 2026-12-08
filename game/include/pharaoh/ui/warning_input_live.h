#ifndef PHARAOH_WARNING_INPUT_LIVE_H
#define PHARAOH_WARNING_INPUT_LIVE_H
#include "pharaoh/ui/warning_scroll_live.h"
#include "pharaoh/ui/generic_button_focus.h"
typedef struct PharaohWarningInputLive {
    const PharaohWarningScrollLive *scroll;
    const int32_t *outer_x; /* 0x00E95110 */
    const int32_t *outer_y; /* 0x00E9510C */
    const int32_t *outer_width; /* 0x00E95108 */
    const int32_t *outer_height; /* 0x00E95104 */
    PharaohImageButtonRecord *image_buttons[4]; /* 0x005C7E98, 0x005C80F0, 0x005C8118, 0x005C8140 */
    PharaohGenericButton *list_buttons; /* 0x005C4830 */
    PharaohGenericButton *close_button; /* 0x005C4810 */
    int32_t *list_focus; /* 0x007056C8 */
    int32_t *close_focus; /* 0x007056C4 */
    const uint8_t *escape_pressed; /* 0x00E38DF8 */
    uint8_t *window; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    void *user;
    void (*tooltip)(void *,int32_t,int32_t,const PharaohImageButtonRecord *,int32_t,int32_t); /* 0x00425BC0 */
    int32_t (*image_mouse)(void *,int32_t,int32_t,PharaohImageButtonRecord *,int32_t); /* 0x00425990 */
    int32_t (*focus)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t); /* 0x00426450 */
    int32_t (*generic_mouse)(void *,int32_t,int32_t,PharaohGenericButton *,int32_t); /* 0x004261D0 */
} PharaohWarningInputLive;
void pharaoh_warning_window_input_live(const PharaohWarningInputLive *); /* 0x004E1E10 */
#endif
