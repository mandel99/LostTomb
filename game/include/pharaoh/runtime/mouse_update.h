#ifndef PHARAOH_RUNTIME_MOUSE_UPDATE_H
#define PHARAOH_RUNTIME_MOUSE_UPDATE_H

#include <stdint.h>

#include "pharaoh/runtime/sound_effect_request.h"

typedef struct PharaohMousePoint {
    int32_t x;
    int32_t y;
} PharaohMousePoint;

typedef struct PharaohMouseUpdateState {
    uint32_t cursor_sample_enabled; /* 0x00E38DCC */
    int32_t cursor_screen_x; /* 0x00E38DC4 */
    int32_t cursor_screen_y; /* 0x00E38DC0 */
    int16_t cursor_sample_x; /* 0x00E38E0A */
    int16_t cursor_sample_y; /* 0x00E38E08 */

    int32_t drag_state; /* 0x00E38E14 */
    int32_t drag_anchor_x; /* 0x00E38E1C */
    int32_t drag_anchor_y; /* 0x00E38E18 */
    int32_t logical_x; /* 0x00E38E34 */
    int32_t logical_y; /* 0x00E38E30 */
    int32_t previous_logical_x; /* 0x00E38E10 */
    int32_t previous_logical_y; /* 0x00E38E0C */

    uint8_t raw_button_bits; /* 0x00E38E07 */
    uint8_t left_button_down; /* 0x00E38E00 */
    uint8_t right_button_down; /* 0x00E38DF4 */
    uint8_t previous_left_button_down; /* 0x00E38DF9 */
    uint8_t previous_right_button_down; /* 0x00E38DED */
    uint8_t left_button_pressed; /* 0x00E38E03 */
    uint8_t left_button_released; /* 0x00E38E04 */
    uint8_t right_button_pressed; /* 0x00E38DF7 */
    uint8_t right_button_released; /* 0x00E38DF8 */
    uint8_t right_button_auxiliary; /* 0x00E38E06 */

    uint32_t pointer_changed; /* 0x00E38E40 */
    uint32_t button_state_changed; /* 0x00E38E38 */
    int32_t cursor_scale_x; /* 0x00E38D9C */
    int32_t cursor_scale_y; /* 0x00E38D98 */
    int32_t viewport_left; /* 0x00E39130 */
    int32_t viewport_top; /* 0x00E39134 */
    int32_t viewport_right; /* 0x00E39138 */
    int32_t viewport_bottom; /* 0x00E3913C */
    uint32_t current_time; /* 0x00E92E0C */
    uint32_t last_pointer_change_time; /* 0x00E36C8C */
    uint32_t time_since_pointer_change; /* 0x00E38E3C */
} PharaohMouseUpdateState;

typedef struct PharaohMouseUpdateOperations {
    void *context;
    /* The native code ignores GetCursorPos's return value. This operation
       supplies the resulting point; callers must provide a valid sample. */
    void (*query_cursor_position)(void *context, /* IAT 0x0056F1CC */
        PharaohMousePoint *point);
} PharaohMouseUpdateOperations;

typedef enum PharaohMouseUpdateStatus {
    PHARAOH_MOUSE_UPDATE_COMPLETE,
    PHARAOH_MOUSE_UPDATE_SIGNED_DIVIDE_OVERFLOW
} PharaohMouseUpdateStatus;

/* Original entry 0x004CF210. State widths follow the native loads/stores;
   the sound request is issued on the left-button down transition. */
PharaohMouseUpdateStatus pharaoh_mouse_update(
    PharaohMouseUpdateState *state,
    const PharaohMouseUpdateOperations *operations,
    PharaohSoundEffectRequestState *sound_state,
    const PharaohSoundEffectRequestOperations *sound_operations);
int32_t pharaoh_mouse_inside_rect(int32_t mouse_x, int32_t mouse_y,
    int32_t x, int32_t y, int32_t width, int32_t height);

#endif
