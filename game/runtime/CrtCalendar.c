#include "runtime/CrtCalendar.h"
#include "core/MemoryStrings.h"
#include "runtime/SettingsIni.h"

#include <stdbool.h>

static int32_t Add32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t Sub32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

static int32_t TransitionMilliseconds(int32_t hour, int32_t minute,
    int32_t second, int32_t millisecond)
{
    uint32_t value = (uint32_t)hour * 60u + (uint32_t)minute;
    value = value * 60u + (uint32_t)second;
    value = value * 1000u + (uint32_t)millisecond;
    return (int32_t)value;
}

void CrtBuildDstTransition(
    CrtCalendarState *state,
    int32_t start,
    int32_t relative,
    uint32_t year,
    int32_t month,
    int32_t occurrence,
    int32_t weekday,
    int32_t day,
    int32_t hour,
    int32_t minute,
    int32_t second,
    int32_t millisecond)
{
    const bool leap = (year & 3u) == 0u;
    const int32_t monthBefore = leap ?
        state->leapMonthPrefix[month] :
        state->commonMonthPrefix[month];
    int32_t yearday;

    if (relative == 1) {
        const int32_t firstDay = Add32(monthBefore, 1);
        const uint32_t weekdaySum = year * 365u +
            (uint32_t)(((int32_t)(year - 1u)) >> 2) +
            (uint32_t)firstDay - 25563u;
        const int32_t firstWeekday = (int32_t)weekdaySum % 7;
        const uint32_t candidate = (uint32_t)firstDay +
            (uint32_t)occurrence * 7u - (uint32_t)firstWeekday +
            (uint32_t)weekday;

        yearday = (int32_t)candidate;
        if (firstWeekday < weekday) yearday = Sub32(yearday, 7);
        if (occurrence == 5) {
            const int32_t monthEnd = leap ?
                state->leapMonthEnd[month] :
                state->commonMonthEnd[month];
            if (yearday > monthEnd) yearday = Sub32(yearday, 7);
        }
    } else {
        yearday = Add32(monthBefore, day);
    }

    if (start == 1) {
        state->dstStart->year = (int32_t)year;
        state->dstStart->yearday = yearday;
        state->dstStart->milliseconds = TransitionMilliseconds(
            hour, minute, second, millisecond);
    } else {
        int32_t milliseconds = TransitionMilliseconds(hour, minute,
            Add32(second, state->daylightSeconds), millisecond);

        state->dstEnd->yearday = yearday;
        if (milliseconds < 0) {
            milliseconds = Add32(milliseconds, 86400000);
            state->dstEnd->yearday = Sub32(yearday, 1);
        } else if (milliseconds >= 86400000) {
            milliseconds = Sub32(milliseconds, 86400000);
            state->dstEnd->yearday = Add32(yearday, 1);
        }
        state->dstEnd->milliseconds = milliseconds;
        state->dstEnd->year = (int32_t)year;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056710D (gmtime):
   it reads the time through a pointer and returns the filled record, the
   native static 0x01266570, or NULL for a negative time. */
CrtBrokenDownTime *CrtUtcBreakdown(
    const CrtCalendarState *state,
    const int32_t *timeValue,
    CrtBrokenDownTime *output)
{
    const int32_t seconds = *timeValue;
    const int32_t fourYearSeconds = 126230400;
    const int32_t commonYearSeconds = 31536000;
    int32_t remaining;
    int32_t year;
    int32_t yearday;
    int32_t month;
    bool leap = false;
    const int32_t *monthEnds;

    if (seconds < 0)
        return NULL;

    remaining = seconds % fourYearSeconds;
    year = (seconds / fourYearSeconds) * 4 + 70;
    if (remaining > commonYearSeconds - 1) {
        remaining -= commonYearSeconds;
        ++year;
        if (remaining > commonYearSeconds - 1) {
            remaining -= commonYearSeconds;
            ++year;
            if (remaining < 31622400) {
                leap = true;
            } else {
                remaining -= 31622400;
                ++year;
            }
        }
    }

    yearday = remaining / 86400;
    monthEnds = leap ? state->leapMonthEnd : state->commonMonthEnd;
    month = 1;
    while (monthEnds[month] < yearday)
        ++month;
    --month;

    output->year = year;
    output->yearday = yearday;
    output->month = month;
    output->day = yearday - monthEnds[month];
    output->weekday = (seconds / 86400 + 4) % 7;
    output->hour = (remaining % 86400) / 3600;
    remaining = (remaining % 86400) % 3600;
    output->minute = remaining / 60;
    output->second = remaining % 60;
    output->daylight = 0;
    return output;
}

static void BuildSystemTransition(
    CrtCalendarState *state,
    int32_t start,
    uint32_t year,
    const CrtSystemTimeRule *rule)
{
    if (rule->year == 0) {
        CrtBuildDstTransition(state, start, 1, year,
            rule->month, rule->day, rule->weekday, 0,
            rule->hour, rule->minute, rule->second, rule->millisecond);
    } else {
        CrtBuildDstTransition(state, start, 0, year,
            rule->month, 0, 0, rule->day,
            rule->hour, rule->minute, rule->second, rule->millisecond);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00566E21. */
uint32_t CrtIsDaylight(
    CrtCalendarState *state,
    const CrtBrokenDownTime *time)
{
    int32_t start;
    int32_t end;
    int32_t day;
    int32_t milliseconds;

    if (state->daylightEnabled == 0)
        return 0;

    if (time->year != state->dstStart->year ||
        time->year != state->dstEnd->year) {
        if (state->timezoneFromOs == 0) {
            CrtBuildDstTransition(state, 1, 1,
                (uint32_t)time->year, 4, 1, 0, 0, 2, 0, 0, 0);
            CrtBuildDstTransition(state, 0, 1,
                (uint32_t)time->year, 10, 5, 0, 0, 2, 0, 0, 0);
        } else {
            BuildSystemTransition(state, 1, (uint32_t)time->year,
                state->daylightRule);
            BuildSystemTransition(state, 0, (uint32_t)time->year,
                state->standardRule);
        }
    }

    start = state->dstStart->yearday;
    end = state->dstEnd->yearday;
    day = time->yearday;
    if (start < end) {
        if (day < start || day > end) return 0;
        if (day > start && day < end) return 1;
    } else {
        if (day < end || day > start) return 1;
        if (day > end && day < start) return 0;
    }

    milliseconds = (int32_t)((((uint32_t)time->hour * 60u +
        (uint32_t)time->minute) * 60u + (uint32_t)time->second) * 1000u);
    if (day == start)
        return (uint32_t)(milliseconds >= state->dstStart->milliseconds);
    return (uint32_t)(milliseconds < state->dstEnd->milliseconds);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00566BAE. */
void CrtInitializeTimezoneOnce(
    uint32_t *initialized,
    CrtTimezoneInitializer initialize,
    void *userData)
{
    if (*initialized == 0) {
        initialize(userData);
        ++*initialized;
    }
}

/* Complete typed C translation of Pharaoh.exe 0x00566BC3. */
void CrtInitializeTimezone(
    CrtTimezoneState *state,
    const CrtTimezoneOperations *operations,
    void *userData)
{
    const char *environment;
    const char *source;
    int32_t parsed;
    int32_t usedDefault;
    uint32_t result;
    uint32_t standardBias;
    size_t length;
    bool negative = false;

    state->calendar->timezoneFromOs = 0;
    state->cacheB = UINT32_MAX;
    state->cacheA = UINT32_MAX;
    environment = operations->getEnvironment(userData, "TZ");
    if (environment == NULL) {
        result = operations->getTimeZoneInformation(
            userData, state->information);
        if (result == UINT32_MAX)
            return;

        standardBias = (uint32_t)state->information->standardBias;
        state->timezoneSeconds =
            (uint32_t)state->information->bias * 60u;
        state->calendar->timezoneFromOs = 1;
        state->calendar->standardRule =
            &state->information->standardDate;
        state->calendar->daylightRule =
            &state->information->daylightDate;
        if (state->information->standardDate.month != 0) {
            state->timezoneSeconds += standardBias * 60u;
        }
        if (state->information->daylightDate.month == 0 ||
            state->information->daylightBias == 0) {
            state->calendar->daylightEnabled = 0;
            state->calendar->daylightSeconds = 0;
        } else {
            state->calendar->daylightEnabled = 1;
            state->calendar->daylightSeconds = (int32_t)(
                ((uint32_t)state->information->daylightBias -
                    standardBias) * 60u);
        }

        parsed = operations->wideCharToMultibyte(userData,
            state->localeCodepage, 0x220u,
            state->information->standardName, -1,
            state->standardName, 0x3f, &usedDefault);
        if (parsed == 0 || usedDefault != 0)
            state->standardName[0] = '\0';
        else
            state->standardName[0x3f] = '\0';

        parsed = operations->wideCharToMultibyte(userData,
            state->localeCodepage, 0x220u,
            state->information->daylightName, -1,
            state->daylightName, 0x3f, &usedDefault);
        if (parsed != 0 && usedDefault == 0) {
            state->daylightName[0x3f] = '\0';
            return;
        }
        state->daylightName[0] = '\0';
        return;
    }

    if (*environment == '\0')
        return;
    if (state->cachedTz != NULL &&
        StringCompare(environment, state->cachedTz) == 0) {
        return;
    }

    operations->release(userData, state->cachedTz);
    length = StringLength(environment);
    state->cachedTz = operations->allocate(userData, length + 1u);
    if (state->cachedTz == NULL)
        return;

    StringCopy(state->cachedTz, environment);
    StringCopyBounded(state->standardName, environment, 3u);
    state->standardName[3] = '\0';
    source = environment + 3;
    if (*source == '-') {
        ++source;
        negative = true;
    }

    parsed = IniParseInteger(source);
    state->timezoneSeconds = (uint32_t)parsed * 3600u;
    while (*source == '+' || (*source >= '0' && *source <= '9'))
        ++source;
    if (*source == ':') {
        ++source;
        parsed = IniParseInteger(source);
        state->timezoneSeconds += (uint32_t)parsed * 60u;
        while (*source >= '0' && *source <= '9')
            ++source;
        if (*source == ':') {
            ++source;
            parsed = IniParseInteger(source);
            state->timezoneSeconds += (uint32_t)parsed;
            while (*source >= '0' && *source <= '9')
                ++source;
        }
    }
    if (negative)
        state->timezoneSeconds = 0u - state->timezoneSeconds;

    state->calendar->daylightEnabled = (int32_t)(int8_t)*source;
    if (state->calendar->daylightEnabled != 0) {
        StringCopyBounded(state->daylightName, source, 3u);
        state->daylightName[3] = '\0';
        return;
    }
    state->daylightName[0] = '\0';
}

typedef struct CrtTimezoneInitializeContext {
    CrtTimezoneState *state;
    const CrtTimezoneOperations *operations;
    void *userData;
} CrtTimezoneInitializeContext;

static void InitializeTimezoneCallback(void *userData)
{
    CrtTimezoneInitializeContext *context = userData;

    CrtInitializeTimezone(context->state, context->operations,
        context->userData);
}

static void EnsureTimezoneInitialized(
    CrtTimezoneState *state,
    const CrtTimezoneOperations *operations,
    void *userData,
    uint32_t *timezoneInitialized)
{
    CrtTimezoneInitializeContext context;

    context.state = state;
    context.operations = operations;
    context.userData = userData;
    CrtInitializeTimezoneOnce(timezoneInitialized,
        InitializeTimezoneCallback, &context);
}

/* Complete typed C translation of Pharaoh.exe 0x00562644. */
CrtBrokenDownTime *CrtLocalTime(
    CrtTimezoneState *state,
    const CrtTimezoneOperations *operations,
    void *userData,
    uint32_t *timezoneInitialized,
    const int32_t *timeValue,
    CrtBrokenDownTime *output)
{
    const int32_t seconds = *timeValue;
    int32_t scratch;
    int32_t value;
    int32_t remainder;
    int32_t days;

    if (seconds < 0)
        return NULL;
    EnsureTimezoneInitialized(state, operations, userData,
        timezoneInitialized);

    if (seconds > 0x3f480 && seconds < 0x7ffc0b7f) {
        scratch = (int32_t)((uint32_t)seconds - state->timezoneSeconds);
        CrtUtcBreakdown(state->calendar, &scratch, output);
        if (state->calendar->daylightEnabled != 0 &&
            CrtIsDaylight(state->calendar, output) != 0) {
            scratch = (int32_t)((uint32_t)scratch -
                (uint32_t)state->calendar->daylightSeconds);
            CrtUtcBreakdown(state->calendar, &scratch, output);
            output->daylight = 1;
        }
        return output;
    }

    CrtUtcBreakdown(state->calendar, &seconds, output);
    value = output->second;
    if (CrtIsDaylight(state->calendar, output) != 0) {
        value = (int32_t)((uint32_t)value -
            (uint32_t)state->calendar->daylightSeconds);
    }
    scratch = (int32_t)((uint32_t)value - state->timezoneSeconds);

    remainder = scratch % 60;
    output->second = remainder;
    if (remainder < 0) {
        output->second = remainder + 60;
        scratch -= 60;
    }
    scratch = scratch / 60 + output->minute;
    remainder = scratch % 60;
    output->minute = remainder;
    if (remainder < 0) {
        output->minute = remainder + 60;
        scratch -= 60;
    }
    scratch = scratch / 60 + output->hour;
    remainder = scratch % 24;
    output->hour = remainder;
    if (remainder < 0) {
        output->hour = remainder + 24;
        scratch -= 24;
    }
    days = scratch / 24;
    if (days > 0) {
        output->weekday = Add32(output->weekday, days) % 7;
        output->day = Add32(output->day, days);
    } else if (days < 0) {
        output->weekday = Add32(Add32(output->weekday, 7), days) % 7;
        output->day = Add32(output->day, days);
        if (output->day <= 0) {
            output->year = Sub32(output->year, 1);
            output->day = Add32(output->day, 31);
            output->yearday = 364;
            output->month = 11;
            return output;
        }
    } else {
        return output;
    }
    output->yearday = Add32(output->yearday, days);
    return output;
}

/* Complete typed C translation of Pharaoh.exe 0x00567206. The caller-owned
   frame preserves the native untouched fields read by the DST predicate. */
int32_t CrtMakeTime(
    CrtTimezoneState *state,
    const CrtTimezoneOperations *operations,
    void *userData,
    uint32_t *timezoneInitialized,
    CrtBrokenDownTime *nativeFrame,
    int32_t year,
    int32_t month,
    int32_t day,
    int32_t hour,
    int32_t minute,
    int32_t second,
    int32_t daylight)
{
    uint32_t yearSince1900 = (uint32_t)year - 1900u;
    uint32_t ordinal;
    uint32_t days;
    uint32_t value;
    uint32_t base;

    if ((int32_t)yearSince1900 < 70 ||
        (int32_t)yearSince1900 > 138) {
        return -1;
    }

    ordinal = (uint32_t)state->calendar->commonMonthPrefix[month] +
        (uint32_t)day;
    if ((yearSince1900 & 3u) == 0u && month > 2)
        ++ordinal;
    EnsureTimezoneInitialized(state, operations, userData,
        timezoneInitialized);

    nativeFrame->yearday = (int32_t)ordinal;
    nativeFrame->year = (int32_t)yearSince1900;
    days = yearSince1900 * 365u + ordinal +
        (uint32_t)(((int32_t)(yearSince1900 - 1u)) >> 2);
    nativeFrame->hour = hour;
    value = ((uint32_t)hour + days * 24u) * 60u;
    value += (uint32_t)minute;
    value = value * 60u + state->timezoneSeconds;
    nativeFrame->month = month - 1;
    value += (uint32_t)second + 0x7c558180u;
    base = value;

    if (daylight == 1) {
        value += (uint32_t)state->calendar->daylightSeconds;
    } else if (daylight == -1 &&
        state->calendar->daylightEnabled != 0) {
        if (CrtIsDaylight(state->calendar, nativeFrame) != 0)
            value = base + (uint32_t)state->calendar->daylightSeconds;
        else
            value = base;
    }
    return (int32_t)value;
}

/* Complete typed C translation of Pharaoh.exe 0x005627A4. */
int32_t CrtCurrentTime(
    CrtTimezoneState *timezone,
    const CrtTimezoneOperations *timezoneOperations,
    const CrtCurrentTimeOperations *clockOperations,
    void *userData,
    uint32_t *timezoneInitialized,
    CrtCurrentTimeState *state,
    CrtBrokenDownTime *nativeFrame,
    int32_t *output)
{
    CrtSystemTime localTime;
    CrtSystemTime systemTime;
    CrtTimeZoneInformation information;
    uint32_t zoneResult;
    int32_t result;

    clockOperations->getLocalTime(userData, &localTime);
    clockOperations->getSystemTime(userData, &systemTime);
    if (systemTime.minute != state->cachedUtc.minute ||
        systemTime.hour != state->cachedUtc.hour ||
        systemTime.day != state->cachedUtc.day ||
        systemTime.month != state->cachedUtc.month ||
        systemTime.year != state->cachedUtc.year) {
        zoneResult = clockOperations->getTimeZoneInformation(
            userData, &information);
        if (zoneResult == UINT32_MAX) {
            state->daylight = -1;
        } else if (zoneResult == 2u &&
            information.daylightDate.month != 0 &&
            information.daylightBias != 0) {
            state->daylight = 1;
        } else {
            state->daylight = 0;
        }
        state->cachedUtc = systemTime;
    }

    result = CrtMakeTime(timezone, timezoneOperations, userData,
        timezoneInitialized, nativeFrame,
        localTime.year, localTime.month, localTime.day,
        localTime.hour, localTime.minute, localTime.second,
        state->daylight);
    if (output != NULL)
        *output = result;
    return result;
}
