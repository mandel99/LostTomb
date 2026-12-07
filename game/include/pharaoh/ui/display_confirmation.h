#ifndef PHARAOH_UI_DISPLAY_CONFIRMATION_H
#define PHARAOH_UI_DISPLAY_CONFIRMATION_H

#include <stdint.h>

typedef struct PharaohDisplayConfirmationState {
    int32_t current_display_mode; /* 0x00E38E68 */
    int32_t confirmed_display_mode; /* 0x00E38EE4 */
    uint32_t opened_tick; /* 0x006057E8 */
    uint8_t current_window; /* 0x00E38DDA */
    uint32_t previous_window; /* 0x0070570C */
    uint8_t redraw_requested; /* 0x00E38DCA */
    uintptr_t main_window; /* 0x00E39140 */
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
