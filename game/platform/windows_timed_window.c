/* Host of the timed window transition: window 4 waits for its deadline. */
#include "pharaoh/platform/windows_timed_window.h"
#include "pharaoh/platform/windows_clock.h"

#include <windows.h>
#include <mmsystem.h>

#include "pharaoh/runtime/timed_window_transition.h"

static int32_t deadline_tick, started_tick; /* 0x006FDCA8/0x006FDCAC */
static uint32_t next_window_storage, transition_value; /* 0x006FDCA4/0x006FDCB0 */

static uint32_t clock_ms(void *data)
{
    (void)data;
    return pharaoh_windows_time_ms(); /* 0x0056F22C */
}

static PharaohTimedWindowTransitionContext transition(uint8_t *window, uint8_t *redraw,
    const uint8_t *advance)
{
    return (PharaohTimedWindowTransitionContext){.deadline_tick = &deadline_tick,
        .started_tick = &started_tick, .advance_input = advance, .current_window_id = window,
        .next_window_id = (const uint8_t *)(const void *)&next_window_storage,
        .redraw_requested = redraw, .clock_user_data = NULL, .get_tick_count = clock_ms};
}

void pharaoh_windows_timed_window_start(uint8_t *window, uint8_t *redraw,
    uint32_t value, uint8_t next_window, int32_t duration_ms)
{
    static const uint8_t no_input = 0;
    const PharaohTimedWindowTransitionContext t = transition(window, redraw, &no_input);
    const PharaohTimedWindowTransitionStartContext start = {&t, &transition_value,
        &next_window_storage};
    pharaoh_timed_window_transition_start(&start, value, next_window, duration_ms);
}

void pharaoh_windows_timed_window_frame(uint8_t *window, uint8_t *redraw,
    uint8_t right_released)
{
    const PharaohTimedWindowTransitionContext t = transition(window, redraw, &right_released);
    pharaoh_timed_window_transition_dispatch(&t);
}

uint32_t *pharaoh_windows_timed_window_value(void)
{
    return &transition_value;
}
