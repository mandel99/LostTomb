#ifndef PHARAOH_UI_IMAGE_BUTTON_INPUT_H
#define PHARAOH_UI_IMAGE_BUTTON_INPUT_H

#include "pharaoh/ui/generic_button_focus.h"

typedef struct PharaohImageButtonInputState {
    int32_t cursor_x; /* 0x00E38E34 */
    int32_t cursor_y; /* 0x00E38E30 */
    int32_t hit_x; /* 0x00E38E2C */
    int32_t hit_y; /* 0x00E38E28 */
    uint8_t left_pressed; /* 0x00E38E03 */
    uint8_t right_pressed; /* 0x00E38DF8 */
    uint8_t left_down; /* 0x00E38E00 */
    uint8_t redraw_requested; /* 0x00E38DCA */
    uint32_t primary_parameter; /* 0x00D3B198 */
    uint32_t secondary_parameter; /* 0x00D3B194 */
    void *user_data;
    /* The native calls the handler DWORD at record +0x10 or +0x14. */
    void (*dispatch)(void *user_data, uint32_t action);
} PharaohImageButtonInputState;

/* Native00425990 reads the trigger AFTER the counted records for its initial
 * gating. trailing_trigger must come from that actual adjacent native storage;
 * it is not the hovered button's trigger. Callback DWORDs are dispatch tokens,
 * never process addresses. Native0047D350's discarded zero result has no effect. */
int32_t pharaoh_image_buttons_handle_mouse(int32_t x, int32_t y,
    PharaohImageButtonRecord *buttons, int32_t count, int16_t trailing_trigger,
    PharaohImageButtonInputState *state);

#endif
