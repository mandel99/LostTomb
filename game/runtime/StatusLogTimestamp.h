#pragma once

#include "runtime/StatusLogFormat.h"
#include "runtime/CrtCalendar.h"

#include <stdint.h>

char *CrtWriteTwoDigits(char *destination, int32_t value);
char *CrtFormatBrokenDownTime(
    const CrtBrokenDownTime *time,
    char output[StatusLogTimestampTextLength]);

/* Typed replacement for native helper 0x004CE8E0; the unused context matches
   StatusLogFormatOperations.refreshTimestampText. */
void StatusLogRefreshTimestampText(void *userData,
    char timestampText[StatusLogTimestampTextLength]);
