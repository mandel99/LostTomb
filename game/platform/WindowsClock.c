/* Millisecond clocks of the host, measured from process start. */
#include "platform/WindowsClock.h"

#include <windows.h>
#include <mmsystem.h>

/* Start above zero, so no sample equals an unset (zero) stamp. */
#define WindowsClockStart UINT32_C(0x10000)

static uint32_t origin;
static int originSet;

static uint32_t ClockOrigin(void)
{
    if (!originSet) {
        origin = timeGetTime() - WindowsClockStart;
        originSet = 1;
    }
    return origin;
}

uint32_t WindowsTimeMs(void)
{
    const uint32_t base = ClockOrigin();
    return timeGetTime() - base;
}

uint32_t WindowsTickCountMs(void)
{
    const uint32_t base = ClockOrigin();
    return GetTickCount() - base;
}
