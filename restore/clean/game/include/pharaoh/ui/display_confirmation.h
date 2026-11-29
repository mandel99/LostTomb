#ifndef PHARAOH_UI_DISPLAY_CONFIRMATION_H
#define PHARAOH_UI_DISPLAY_CONFIRMATION_H

#include <stdint.h>

typedef struct PharaohDisplayConfirmationState {
    int32_t current_display_mode;
    int32_t confirmed_display_mode;
    uint32_t opened_tick;
    uint8_t current_window;
    uint32_t previous_window;
    uint8_t redraw_requested;
    uintptr_t main_window;
} PharaohDisplayConfirmationState;

typedef uint32_t (*PharaohDisplayConfirmationClock)(void *user_data);
typedef int32_t (*PharaohDisplayConfirmationPostMessage)(
    void *user_data, uintptr_t window, uint32_t message,
    uintptr_t wparam, intptr_t lparam);

void pharaoh_display_confirmation_open(
    PharaohDisplayConfirmationState *state,
    PharaohDisplayConfirmationClock clock,
    void *clock_user_data); /* 0x00402DA0 */

void pharaoh_display_confirmation_timeout(
    PharaohDisplayConfirmationState *state,
    PharaohDisplayConfirmationPostMessage post_message,
    void *post_user_data); /* 0x00402DE0 */

void pharaoh_display_check_button_ok(
    PharaohDisplayConfirmationState *state); /* 0x00402E10 */

#endif
