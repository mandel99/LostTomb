#pragma once

#include <stdint.h>

/* The host's millisecond clocks (timeGetTime at IAT 0x0056F22C and
   GetTickCount), counted from the first call in this process.

   The game compares these samples as signed 32-bit values against deadlines
   that start at zero (0x0040F250 clears the animation stamps, 0x0040F270
   tests them with JL). Raw Windows time turns negative after 24.8 days of
   uptime, and then no deadline ever passes: building animations freeze. The
   original has that defect; the host keeps the samples small and positive
   instead. Both clocks share one origin, so their differences are unchanged. */
uint32_t WindowsTimeMs(void);       /* timeGetTime */
uint32_t WindowsTickCountMs(void); /* GetTickCount */
