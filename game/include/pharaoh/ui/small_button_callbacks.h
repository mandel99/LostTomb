#ifndef PHARAOH_UI_SMALL_BUTTON_CALLBACKS_H
#define PHARAOH_UI_SMALL_BUTTON_CALLBACKS_H

#include <stdint.h>

typedef struct PharaohMapViewPoint {
    int16_t x;
    int16_t y;
    uint8_t reserved[28];
} PharaohMapViewPoint;

/* Shared40A090/409520 algorithm over actual scalar cells. The two scroll
 * pointers borrow exactly the Native WORDs (775910/77590C); they may point at
 * the first two bytes of their DWORD owners. memcpy reads two bytes without
 * an incompatible int16/int32 alias. No point-bank or UI owner is copied.
 * refresh_map_point is the genuine442800 child, required when enabled==1. */
typedef struct PharaohSmallButtonMapViewBorrowedState {
    const uint32_t *enabled; /* 0x00605A3C */
    const uint32_t *selected_map_point; /* 0x00784F10 */
    const void *scroll_x_word; /* 0x00775910 */
    const void *scroll_y_word; /* 0x0077590C */
    int16_t *committed_map_point; /* 0x007848DC */
    PharaohMapViewPoint *map_points; /* 0x007843D8 */
    uint8_t *current_window; /* 0x00E38DDA */
    uint8_t *redraw_requested; /* 0x00E38DCA */
    void (*refresh_map_point)(void *user_data); /* 0x00442800 */
    void *user_data;
} PharaohSmallButtonMapViewBorrowedState;

void pharaoh_small_button_commit_map_view_borrowed(
    const PharaohSmallButtonMapViewBorrowedState *);

typedef struct PharaohSmallButtonState {
    uint32_t secondary_parameter; /* 0x00D3B194 */
    /* Native settings 0x00E38EBC, not timer activity. */
    int32_t custom_scenario; /* 0x00E38EBC */
    uint32_t timer_first; /* 0x00D3B130 */
    uint32_t timer_mode; /* 0x00D3B138 */
    uint32_t timer_value; /* 0x00D3A6E4 */
    uint32_t timer_last; /* 0x00D3B128 */
    int32_t message_id; /* 0x00EADD54 */
    uint32_t map_view_commit_enabled; /* 0x00605A3C */
    uint32_t selected_map_point; /* 0x00784F10 */
    int16_t hit_scroll_x; /* 0x00775910 */
    int16_t hit_scroll_y; /* 0x0077590C */
    int16_t committed_map_point; /* 0x007848DC */
    PharaohMapViewPoint *map_points; /* 0x007843D8 */
    uint8_t current_window; /* 0x00E38DDA */
    uint8_t redraw_requested; /* 0x00E38DCA */
    int32_t active_advisor; /* 0x00605A44 */
    const int32_t *advisor_help_topics; /* 0x00576148, 15 messages */
    uint32_t button_parameter; /* 0x00D3B198 */
    int32_t shown_advisor; /* 0x00E38EA4 */
    const uint8_t *advisor_available; /* 0x006FDC88, one byte per advisor */
    void (*open_message)(void *user_data, int32_t message,
        int32_t background, int32_t templated); /* 0x004C5BF0 */
    void (*start_timer)(void *user_data, int32_t first, int32_t mode,
        int32_t duration); /* 0x0041AA20 */
    void (*refresh_map_point)(void *user_data); /* 0x00442800 */
    void *user_data;
} PharaohSmallButtonState;

void pharaoh_small_button_show_message_29(PharaohSmallButtonState *state);
void pharaoh_small_button_advisor_help(PharaohSmallButtonState *state); /* 0x00407290 */
void pharaoh_small_button_open_editor_event_list(PharaohSmallButtonState *state); /* 0x00409130 */
void pharaoh_small_button_open_editor_gods(PharaohSmallButtonState *state); /* 0x00409140 */
void pharaoh_small_button_select_advisor(PharaohSmallButtonState *state); /* 0x0040B4E0 */
void pharaoh_small_button_open_editor_trade_prices(PharaohSmallButtonState *state); /* 0x0040CE60 */
void pharaoh_small_button_open_world_map(PharaohSmallButtonState *state); /* 0x00409530 */
void pharaoh_small_button_resource_settings_help(PharaohSmallButtonState *state); /* 0x00559DE0 */
void pharaoh_small_button_select_secondary_window(
    PharaohSmallButtonState *state);
void pharaoh_small_button_show_message_32(PharaohSmallButtonState *state);
void pharaoh_small_button_start_timer(PharaohSmallButtonState *state);
void pharaoh_small_button_show_selected_message(
    PharaohSmallButtonState *state);
void pharaoh_small_button_commit_map_view(PharaohSmallButtonState *state);
void pharaoh_small_button_commit_map_view_duplicate(
    PharaohSmallButtonState *state);

#endif
