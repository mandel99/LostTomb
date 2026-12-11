/* Millisecond clocks of the host, measured from process start. */
#include "pharaoh/platform/windows_clock.h"

#include <windows.h>
#include <mmsystem.h>

/* Start above zero, so no sample equals an unset (zero) stamp. */
#define PHARAOH_WINDOWS_CLOCK_START UINT32_C(0x10000)

static uint32_t origin;
static int origin_set;

static uint32_t clock_origin(void)
{
    if (!origin_set) {
        origin = timeGetTime() - PHARAOH_WINDOWS_CLOCK_START;
        origin_set = 1;
    }
    return origin;
}

uint32_t pharaoh_windows_time_ms(void)
{
    const uint32_t base = clock_origin();
    return timeGetTime() - base;
}

uint32_t pharaoh_windows_tick_count_ms(void)
{
    const uint32_t base = clock_origin();
    return GetTickCount() - base;
}
