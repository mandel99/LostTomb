#ifndef PHARAOH_RUNTIME_TIMED_WINDOW_TRANSITION_H
#define PHARAOH_RUNTIME_TIMED_WINDOW_TRANSITION_H

#include <stdint.h>

typedef struct PharaohTimedWindowTransitionContext {
    int32_t *deadline_tick;                 /* 0x006FDCA8 */
    int32_t *started_tick;                  /* 0x006FDCAC */
    const uint8_t *advance_input;           /* 0x00E38DF8 */
    uint8_t *current_window_id;             /* 0x00E38DDA */
    const uint8_t *next_window_id;          /* 0x006FDCA4, low byte */
    uint8_t *redraw_requested;              /* 0x00E38DCA */
    void *clock_user_data;
    uint32_t (*get_tick_count)(void *user_data); /* 0x0056F22C */
} PharaohTimedWindowTransitionContext;

typedef struct PharaohTimedWindowTransitionStartContext {
    const PharaohTimedWindowTransitionContext *transition;
    uint32_t *transition_value;             /* 0x006FDCB0 */
    /* The native stores the window argument as a DWORD. */
    uint32_t *next_window_storage;          /* 0x006FDCA4 */
} PharaohTimedWindowTransitionStartContext;

/* Complete typed C translation of native 0x0041AA20. */
void pharaoh_timed_window_transition_start(
    const PharaohTimedWindowTransitionStartContext *context,
    uint32_t transition_value, uint8_t next_window_id,
    int32_t duration_ms);

/* Native helper 0x0041AA60, selected by dispatcher state 0x04. */
void pharaoh_timed_window_transition_dispatch(
    const PharaohTimedWindowTransitionContext *context);

#endif
