#ifndef PHARAOH_PLATFORM_WINDOWS_TIMED_WINDOW_H
#define PHARAOH_PLATFORM_WINDOWS_TIMED_WINDOW_H
#include <stdint.h>

/* Host cells of the native timed window transition: 0x006FDCA4 next window,
   0x006FDCA8 deadline, 0x006FDCAC start tick and 0x006FDCB0 its value. */

/* 0x0041AA20 over the window byte the caller owns. */
void pharaoh_windows_timed_window_start(uint8_t *window, uint8_t *redraw,
    uint32_t value, uint8_t next_window, int32_t duration_ms);

/* 0x0041AA60, the input of window 4: the deadline or a right release
   (0x00E38DF8) moves to the stored window. */
void pharaoh_windows_timed_window_frame(uint8_t *window, uint8_t *redraw,
    uint8_t right_released);

/* The value 0x006FDCB0 the last start stored: what the speech screen
   0x0041A850 draws in window 4 (0 briefing, 1 still, 2 victory). */
uint32_t *pharaoh_windows_timed_window_value(void);

#endif
