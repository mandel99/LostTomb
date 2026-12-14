#include "runtime/StatusLogTimestamp.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <string.h>

static const char statusLogWeekdayNames[7][3] = {
    { 'S', 'u', 'n' }, { 'M', 'o', 'n' }, { 'T', 'u', 'e' },
    { 'W', 'e', 'd' }, { 'T', 'h', 'u' }, { 'F', 'r', 'i' },
    { 'S', 'a', 't' }
};

static const char statusLogMonthNames[12][3] = {
    { 'J', 'a', 'n' }, { 'F', 'e', 'b' }, { 'M', 'a', 'r' },
    { 'A', 'p', 'r' }, { 'M', 'a', 'y' }, { 'J', 'u', 'n' },
    { 'J', 'u', 'l' }, { 'A', 'u', 'g' }, { 'S', 'e', 'p' },
    { 'O', 'c', 't' }, { 'N', 'o', 'v' }, { 'D', 'e', 'c' }
};

/* Complete zero-callee C translation of Pharaoh.exe 0x0056261C. */
char *CrtWriteTwoDigits(char *destination, int32_t value)
{
    destination[0] = (char)('0' + value / 10);
    destination[1] = (char)('0' + value % 10);
    return destination + 2;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0056256E. */
char *CrtFormatBrokenDownTime(
    const CrtBrokenDownTime *time,
    char output[StatusLogTimestampTextLength])
{
    char *cursor;

    memcpy(output, statusLogWeekdayNames[time->weekday], 3);
    output[3] = ' ';
    memcpy(output + 4, statusLogMonthNames[time->month], 3);
    output[7] = ' ';
    cursor = CrtWriteTwoDigits(output + 8, time->day);
    *cursor++ = ' ';
    cursor = CrtWriteTwoDigits(cursor, time->hour);
    *cursor++ = ':';
    cursor = CrtWriteTwoDigits(cursor, time->minute);
    *cursor++ = ':';
    cursor = CrtWriteTwoDigits(cursor, time->second);
    *cursor++ = ' ';
    cursor = CrtWriteTwoDigits(cursor, time->year / 100 + 19);
    cursor = CrtWriteTwoDigits(cursor, time->year % 100);
    *cursor++ = '\n';
    *cursor = '\0';
    return output;
}

void StatusLogRefreshTimestampText(void *userData,
    char timestampText[StatusLogTimestampTextLength])
{
    SYSTEMTIME localTime;
    (void)userData;
    GetLocalTime(&localTime);

    memcpy(timestampText, statusLogWeekdayNames[localTime.wDayOfWeek], 3);
    timestampText[3] = ' ';
    memcpy(timestampText + 4,
        statusLogMonthNames[localTime.wMonth - 1], 3);
    timestampText[7] = ' ';
    CrtWriteTwoDigits(timestampText + 8, localTime.wDay);
    timestampText[10] = ' ';
    CrtWriteTwoDigits(timestampText + 11, localTime.wHour);
    timestampText[13] = ':';
    CrtWriteTwoDigits(timestampText + 14, localTime.wMinute);
    timestampText[16] = ':';
    CrtWriteTwoDigits(timestampText + 17, localTime.wSecond);
    timestampText[19] = ' ';
    CrtWriteTwoDigits(timestampText + 20, localTime.wYear / 100);
    CrtWriteTwoDigits(timestampText + 22, localTime.wYear % 100);
    timestampText[24] = '\n';
    timestampText[25] = '\0';
}
