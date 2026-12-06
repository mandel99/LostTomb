#include "pharaoh/ui/display_confirmation.h"
#include "pharaoh/ui/window_ids.h"

/* Complete C translation of Pharaoh.exe 0x00402DA0. */
void pharaoh_display_confirmation_open(
    PharaohDisplayConfirmationState *state,
    PharaohDisplayConfirmationClock clock,
    void *clock_user_data)
{
    if (state->current_display_mode > state->confirmed_display_mode &&
        state->current_display_mode > 1) {
        state->opened_tick = clock(clock_user_data);
        state->previous_window = state->current_window;
        state->current_window = WindowDisplayConfirm;
        state->redraw_requested = 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00402DE0. */
void pharaoh_display_confirmation_timeout(
    PharaohDisplayConfirmationState *state,
    PharaohDisplayConfirmationPostMessage post_message,
    void *post_user_data)
{
    (void)post_message(post_user_data, state->main_window,
                       0x100u, 0x76u, 0);
    state->redraw_requested = 1;
    state->current_window = (uint8_t)state->previous_window;
}

/* Complete C translation of Pharaoh.exe 0x00402E10. */
void pharaoh_display_check_button_ok(PharaohDisplayConfirmationState *state)
{
    state->confirmed_display_mode = state->current_display_mode;
    state->current_window = (uint8_t)state->previous_window;
    state->redraw_requested = 1;
}
