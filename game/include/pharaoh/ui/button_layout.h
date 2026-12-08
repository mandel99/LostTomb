#ifndef PHARAOH_UI_BUTTON_LAYOUT_H
#define PHARAOH_UI_BUTTON_LAYOUT_H

#include <stdint.h>

#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/ui/menu_button_layout_init.h"

typedef struct PharaohMenuLayoutSlot {
    PharaohMenuLayoutNode *node;
    int32_t initialized;
} PharaohMenuLayoutSlot;

typedef struct PharaohLayoutHighlightState {
    int32_t edit_mode; /* 0x00E94D98 */
    int32_t mouse_x, mouse_y; /* 0x00E38E34/E38E30 */
    int32_t marked_x, marked_y; /* 0x00E94600/04 */
    int32_t marked_key_x, marked_key_y; /* 0x00E945F8/FC */
    int32_t marked_width, marked_height; /* 0x00E94608/0C */
    void *user_data;
    void (*clear_highlight)(void *user_data); /* 0x004D6050 */
    void (*draw_border)(void *user_data, int32_t style, int32_t x, /* 0x00536C30 */
        int32_t y, int32_t width, int32_t height, uint32_t color);
} PharaohLayoutHighlightState;

void pharaoh_ui_layout_highlight(PharaohLayoutHighlightState *state,
    int32_t kind, int32_t x, int32_t y, int32_t width, int32_t height,
    int32_t base_x, int32_t base_y, int32_t offset_x, int32_t offset_y);

typedef struct PharaohButtonLayoutState {
    int32_t window_key; /* 0x00E38DDA, byte window id */
    int32_t window_seven_layout_base; /* 0x00605A44 */
    int32_t highlight_mode; /* 0x00E94D98 */
    PharaohMenuLayoutSlot *slots_by_key;

    const PharaohGenericButton *selected_button; /* 0x00E94DA0 */
    int32_t selected_button_index; /* 0x00E94DA4 */
    int32_t selected_left; /* 0x00E94600 */
    int32_t selected_top; /* 0x00E94604 */
    int32_t selected_width; /* 0x00E94608 */
    int32_t selected_height; /* 0x00E9460C */
    int32_t highlighted_button_index; /* 0x00E945F8 */
    int32_t highlight_auxiliary_state; /* 0x00E945FC */

    /* Optional borrowed E94618 table: lists[1] and buttons_initialized are
       used in place. NULL preserves the normalized slots_by_key path. */
    PharaohUiLayoutEntry *actual_entries_by_key; /* 0x00E94618 */
} PharaohButtonLayoutState;

typedef struct PharaohButtonLayoutOperations {
    void *context;
    void (*set_clip_rectangle)(void *context, /* 0x00536820 */
        int32_t left, int32_t top, int32_t width, int32_t height);
    void (*draw_highlight_rectangle)(void *context, int32_t style, /* 0x00536C30 */
        int32_t x, int32_t y, int32_t width, int32_t height,
        uint32_t color);
} PharaohButtonLayoutOperations;

/* Original entry 0x004D6740. button_count is intentionally unused by the
   native function; button_index is a one-based hit result from the caller. */
int32_t pharaoh_ui_layout_buttons(PharaohButtonLayoutState *state,
    const PharaohButtonLayoutOperations *operations,
    int32_t origin_x, int32_t origin_y,
    PharaohGenericButton *buttons, int32_t button_count,
    int32_t button_index);

#endif
