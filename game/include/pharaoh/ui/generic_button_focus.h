#ifndef PHARAOH_UI_GENERIC_BUTTON_FOCUS_H
#define PHARAOH_UI_GENERIC_BUTTON_FOCUS_H

#include <stdint.h>

#include "pharaoh/ui/main_menu.h"
#include "pharaoh/ui/generic_button_input.h"

typedef struct PharaohGenericButtonFocusState {
    int32_t hit_mouse_y; /* 0x00E38E28 */
    int32_t hit_mouse_x; /* 0x00E38E2C */
} PharaohGenericButtonFocusState;

typedef struct PharaohImageButtonRecord {
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
    int16_t trigger;
    int16_t image_group;
    int16_t image_offset;
    uint8_t reserved_0e[10];
    uint8_t enabled;
    uint8_t activation_ticks;
    uint8_t pressed;
    uint8_t animation;
    uint8_t reserved_1c[8];
} PharaohImageButtonRecord;

typedef struct PharaohImageButtonDrawState {
    const int32_t *sprite_group_bases; /* 0x00F55BB4 */
    int32_t *draw_x; /* 0x00D3B5E0 */
    int32_t *draw_y; /* 0x00D3B5DC */
    int32_t *active_sprite_image; /* 0x00D3B5C0 */
    uint8_t *ui_redraw; /* 0x00E38DC9 */
    const uint8_t *window_redraw_requested; /* 0x00E38DCA */
    uint8_t *force_refresh; /* 0x00E38DC8 */
    /* 0x0053E590, receiver 0x00F55BB0 */
    void (*draw_sprite)(void *user_data, int32_t image,
        int32_t x, int32_t y);
    void *user_data;
} PharaohImageButtonDrawState;

typedef struct PharaohSquareButtonRecord {
    int16_t x;
    int16_t y;
    int16_t image;
    int16_t size;
    uint32_t callback_token;
    uint8_t pressed;
    uint8_t countdown;
    uint8_t repeat;
    uint8_t trigger;
    uint32_t primary_parameter;
    uint32_t secondary_parameter;
} PharaohSquareButtonRecord;

typedef uint32_t (*PharaohSquareButtonClock)(void *user_data);
typedef void (*PharaohSquareButtonDispatch)(
    void *user_data, uint32_t callback_token);

typedef struct PharaohSquareButtonInputState {
    uint32_t last_repeat_tick; /* 0x00705690 */
    int32_t cursor_x; /* 0x00E38E34 */
    int32_t cursor_y; /* 0x00E38E30 */
    int32_t editor_map_preview; /* 0x00605A38 */
    uint8_t current_window_id; /* 0x00E38DDA */
    uint32_t editor_mode; /* 0x00605A3C */
    uint8_t left_went_down; /* 0x00E38E03 */
    uint8_t left_clicked; /* 0x00E38E02 */
    uint8_t left_down; /* 0x00E38E00 */
    const uint8_t *repeat_schedule; /* 0x005C9268 */
    int32_t focused_building; /* 0x007056B8 */
    uint32_t primary_parameter; /* 0x00D3B198 */
    uint32_t secondary_parameter; /* 0x00D3B194 */
    uint32_t repeat_value; /* 0x00D3B190 */
    PharaohSquareButtonClock clock; /* timeGetTime, IAT 0x0056F22C */
    PharaohSquareButtonDispatch dispatch;
    void *user_data;
} PharaohSquareButtonInputState;

typedef struct PharaohMenuBarFocusRecord {
    int16_t left;
    int16_t right;
    int16_t top;
    int16_t reserved_06;
    uint8_t reserved_08[8];
} PharaohMenuBarFocusRecord;

/* Native16-byte menu-item view. Focus/draw observe these two signed WORDs;
 * callback/parameter bytes stay opaque until their own consumers are bound. */
typedef struct PharaohMenuDropdownRow {
    int16_t relative_y,text_entry;
    uint8_t reserved_04[12];
} PharaohMenuDropdownRow;
typedef struct PharaohMenuDropdownFocusContext {
    const int32_t *cursor_x; /* 0x00E38E34, logical, not the screen cursor */
    const int32_t *cursor_y; /* 0x00E38E30 */
    const uint32_t *selected_header; /* 0x00705730 */
    const int32_t *column_widths; /* 0x00E945D0, read through 0x004D5F60 */
} PharaohMenuDropdownFocusContext;
/* Complete00426150; source index, width multiply and coordinates wrap32. */
int32_t pharaoh_menu_dropdown_focus(const PharaohMenuDropdownFocusContext *,
    const PharaohMenuDropdownRow *,int32_t count,int32_t x,int32_t y);

typedef struct PharaohButtonHitState {
    int32_t hit_mouse_x;
    int32_t hit_mouse_y;
    int32_t focused_id;
} PharaohButtonHitState;

/* Host form of 0x00426450 over packed rectangles. Returns the first hit
   button as a one-based index and updates hit_mouse_y/x only on a hit. */
int32_t pharaoh_generic_rects_get_focus(
    int32_t origin_x, int32_t origin_y,
    const PharaohMenuRect *rectangles, int32_t rectangle_count,
    int32_t cursor_x, int32_t cursor_y,
    PharaohGenericButtonFocusState *focus_state);
/* Pharaoh.exe 0x00426450 over the native 0x1C-byte button records; the
   cursor is the native 0x00E38E34/0x00E38E30 pair. */
int32_t pharaoh_generic_buttons_get_focus(int32_t origin_x,int32_t origin_y,
    const PharaohGenericButton *buttons,int32_t count,int32_t cursor_x,int32_t cursor_y,
    PharaohGenericButtonFocusState *state);
void pharaoh_image_buttons_clear_radio(
    PharaohImageButtonRecord *buttons, int32_t button_count,
    uint8_t *redraw_requested);
void pharaoh_image_buttons_decay(
    PharaohImageButtonRecord *buttons, int32_t button_count,
    uint8_t *redraw_requested);
void pharaoh_image_buttons_draw(int32_t origin_x, int32_t origin_y,
    PharaohImageButtonRecord *buttons, int32_t button_count,
    PharaohImageButtonDrawState *state);
void pharaoh_image_buttons_set_tooltip(int32_t origin_x, int32_t origin_y,
    const PharaohImageButtonRecord *buttons, int32_t button_count,
    int32_t first_tooltip_id, int32_t cursor_x, int32_t cursor_y,
    PharaohButtonHitState *hit_state);
void pharaoh_square_buttons_get_focus(int32_t origin_x, int32_t origin_y,
    const PharaohSquareButtonRecord *buttons, int32_t button_count,
    int32_t first_button_id, int32_t cursor_x, int32_t cursor_y,
    PharaohButtonHitState *hit_state);
int32_t pharaoh_square_buttons_handle_mouse(
    int32_t origin_x, int32_t origin_y,
    PharaohSquareButtonRecord *buttons, int32_t button_count,
    PharaohSquareButtonInputState *state);
int32_t pharaoh_menu_bar_focus(const PharaohMenuBarFocusRecord *entries,
    int32_t entry_count, int32_t cursor_x, int32_t cursor_y);
/* Native 0x00504630 reads the building info origin cells itself. */
void pharaoh_building_info_draw_palace_foreground(
    const int32_t *building_info_x, const int32_t *building_info_y,
    PharaohSquareButtonRecord tax_arrow_buttons[2],
    PharaohButtonHitState *hit_state,
    PharaohSquareButtonInputState *input_state);
void pharaoh_building_info_draw_advisor_buttons(
    int32_t building_info_x, int32_t building_info_y,
    int32_t building_info_height, const int32_t shown[15],
    const uint8_t tutorial_flags[15],
    PharaohImageButtonRecord *const tutorial_buttons[15],
    PharaohImageButtonDrawState *draw_state);

#endif
