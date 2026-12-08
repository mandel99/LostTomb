#include "pharaoh/runtime/crt_calendar.h"
#include "pharaoh/core/memory_strings.h"
#include "pharaoh/runtime/settings_ini.h"

#include <stdbool.h>

static int32_t add32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t sub32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

static int32_t transition_milliseconds(int32_t hour, int32_t minute,
    int32_t second, int32_t millisecond)
{
    uint32_t value = (uint32_t)hour * 60u + (uint32_t)minute;
    value = value * 60u + (uint32_t)second;
    value = value * 1000u + (uint32_t)millisecond;
    return (int32_t)value;
}

void pharaoh_crt_build_dst_transition(
    PharaohCrtCalendarState *state,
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
    const int32_t month_before = leap ?
        state->leap_month_prefix[month] :
        state->common_month_prefix[month];
    int32_t yearday;

    if (relative == 1) {
        const int32_t first_day = add32(month_before, 1);
        const uint32_t weekday_sum = year * 365u +
            (uint32_t)(((int32_t)(year - 1u)) >> 2) +
            (uint32_t)first_day - 25563u;
        const int32_t first_weekday = (int32_t)weekday_sum % 7;
        const uint32_t candidate = (uint32_t)first_day +
            (uint32_t)occurrence * 7u - (uint32_t)first_weekday +
            (uint32_t)weekday;

        yearday = (int32_t)candidate;
        if (first_weekday < weekday) yearday = sub32(yearday, 7);
        if (occurrence == 5) {
            const int32_t month_end = leap ?
                state->leap_month_end[month] :
                state->common_month_end[month];
            if (yearday > month_end) yearday = sub32(yearday, 7);
        }
    } else {
        yearday = add32(month_before, day);
    }

    if (start == 1) {
        state->dst_start->year = (int32_t)year;
        state->dst_start->yearday = yearday;
        state->dst_start->milliseconds = transition_milliseconds(
            hour, minute, second, millisecond);
    } else {
        int32_t milliseconds = transition_milliseconds(hour, minute,
            add32(second, state->daylight_seconds), millisecond);

        state->dst_end->yearday = yearday;
        if (milliseconds < 0) {
            milliseconds = add32(milliseconds, 86400000);
            state->dst_end->yearday = sub32(yearday, 1);
        } else if (milliseconds >= 86400000) {
            milliseconds = sub32(milliseconds, 86400000);
            state->dst_end->yearday = add32(yearday, 1);
        }
        state->dst_end->milliseconds = milliseconds;
        state->dst_end->year = (int32_t)year;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056710D (gmtime):
   it reads the time through a pointer and returns the filled record, the
   native static 0x01266570, or NULL for a negative time. */
PharaohCrtBrokenDownTime *pharaoh_crt_utc_breakdown(
    const PharaohCrtCalendarState *state,
    const int32_t *time_value,
    PharaohCrtBrokenDownTime *output)
{
    const int32_t seconds = *time_value;
    const int32_t four_year_seconds = 126230400;
    const int32_t common_year_seconds = 31536000;
    int32_t remaining;
    int32_t year;
    int32_t yearday;
    int32_t month;
    bool leap = false;
    const int32_t *month_ends;

    if (seconds < 0)
        return NULL;

    remaining = seconds % four_year_seconds;
    year = (seconds / four_year_seconds) * 4 + 70;
    if (remaining > common_year_seconds - 1) {
        remaining -= common_year_seconds;
        ++year;
        if (remaining > common_year_seconds - 1) {
            remaining -= common_year_seconds;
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
    month_ends = leap ? state->leap_month_end : state->common_month_end;
    month = 1;
    while (month_ends[month] < yearday)
        ++month;
    --month;

    output->year = year;
    output->yearday = yearday;
    output->month = month;
    output->day = yearday - month_ends[month];
    output->weekday = (seconds / 86400 + 4) % 7;
    output->hour = (remaining % 86400) / 3600;
    remaining = (remaining % 86400) % 3600;
    output->minute = remaining / 60;
    output->second = remaining % 60;
    output->daylight = 0;
    return output;
}

static void build_system_transition(
    PharaohCrtCalendarState *state,
    int32_t start,
    uint32_t year,
    const PharaohCrtSystemTimeRule *rule)
{
    if (rule->year == 0) {
        pharaoh_crt_build_dst_transition(state, start, 1, year,
            rule->month, rule->day, rule->weekday, 0,
            rule->hour, rule->minute, rule->second, rule->millisecond);
    } else {
        pharaoh_crt_build_dst_transition(state, start, 0, year,
            rule->month, 0, 0, rule->day,
            rule->hour, rule->minute, rule->second, rule->millisecond);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00566E21. */
uint32_t pharaoh_crt_is_daylight(
    PharaohCrtCalendarState *state,
    const PharaohCrtBrokenDownTime *time)
{
    int32_t start;
    int32_t end;
    int32_t day;
    int32_t milliseconds;

    if (state->daylight_enabled == 0)
        return 0;

    if (time->year != state->dst_start->year ||
        time->year != state->dst_end->year) {
        if (state->timezone_from_os == 0) {
            pharaoh_crt_build_dst_transition(state, 1, 1,
                (uint32_t)time->year, 4, 1, 0, 0, 2, 0, 0, 0);
            pharaoh_crt_build_dst_transition(state, 0, 1,
                (uint32_t)time->year, 10, 5, 0, 0, 2, 0, 0, 0);
        } else {
            build_system_transition(state, 1, (uint32_t)time->year,
                state->daylight_rule);
            build_system_transition(state, 0, (uint32_t)time->year,
                state->standard_rule);
        }
    }

    start = state->dst_start->yearday;
    end = state->dst_end->yearday;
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
        return (uint32_t)(milliseconds >= state->dst_start->milliseconds);
    return (uint32_t)(milliseconds < state->dst_end->milliseconds);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00566BAE. */
void pharaoh_crt_initialize_timezone_once(
    uint32_t *initialized,
    PharaohCrtTimezoneInitializer initialize,
    void *user_data)
{
    if (*initialized == 0) {
        initialize(user_data);
        ++*initialized;
    }
}

/* Complete typed C translation of Pharaoh.exe 0x00566BC3. */
void pharaoh_crt_initialize_timezone(
    PharaohCrtTimezoneState *state,
    const PharaohCrtTimezoneOperations *operations,
    void *user_data)
{
    const char *environment;
    const char *source;
    int32_t parsed;
    int32_t used_default;
    uint32_t result;
    uint32_t standard_bias;
    size_t length;
    bool negative = false;

    state->calendar->timezone_from_os = 0;
    state->cache_b = UINT32_MAX;
    state->cache_a = UINT32_MAX;
    environment = operations->get_environment(user_data, "TZ");
    if (environment == NULL) {
        result = operations->get_time_zone_information(
            user_data, state->information);
        if (result == UINT32_MAX)
            return;

        standard_bias = (uint32_t)state->information->standard_bias;
        state->timezone_seconds =
            (uint32_t)state->information->bias * 60u;
        state->calendar->timezone_from_os = 1;
        state->calendar->standard_rule =
            &state->information->standard_date;
        state->calendar->daylight_rule =
            &state->information->daylight_date;
        if (state->information->standard_date.month != 0) {
            state->timezone_seconds += standard_bias * 60u;
        }
        if (state->information->daylight_date.month == 0 ||
            state->information->daylight_bias == 0) {
            state->calendar->daylight_enabled = 0;
            state->calendar->daylight_seconds = 0;
        } else {
            state->calendar->daylight_enabled = 1;
            state->calendar->daylight_seconds = (int32_t)(
                ((uint32_t)state->information->daylight_bias -
                    standard_bias) * 60u);
        }

        parsed = operations->wide_char_to_multibyte(user_data,
            state->locale_codepage, 0x220u,
            state->information->standard_name, -1,
            state->standard_name, 0x3f, &used_default);
        if (parsed == 0 || used_default != 0)
            state->standard_name[0] = '\0';
        else
            state->standard_name[0x3f] = '\0';

        parsed = operations->wide_char_to_multibyte(user_data,
            state->locale_codepage, 0x220u,
            state->information->daylight_name, -1,
            state->daylight_name, 0x3f, &used_default);
        if (parsed != 0 && used_default == 0) {
            state->daylight_name[0x3f] = '\0';
            return;
        }
        state->daylight_name[0] = '\0';
        return;
    }

    if (*environment == '\0')
        return;
    if (state->cached_tz != NULL &&
        pharaoh_string_compare(environment, state->cached_tz) == 0) {
        return;
    }

    operations->release(user_data, state->cached_tz);
    length = pharaoh_string_length(environment);
    state->cached_tz = operations->allocate(user_data, length + 1u);
    if (state->cached_tz == NULL)
        return;

    pharaoh_string_copy(state->cached_tz, environment);
    pharaoh_string_copy_bounded(state->standard_name, environment, 3u);
    state->standard_name[3] = '\0';
    source = environment + 3;
    if (*source == '-') {
        ++source;
        negative = true;
    }

    parsed = pharaoh_ini_parse_integer(source);
    state->timezone_seconds = (uint32_t)parsed * 3600u;
    while (*source == '+' || (*source >= '0' && *source <= '9'))
        ++source;
    if (*source == ':') {
        ++source;
        parsed = pharaoh_ini_parse_integer(source);
        state->timezone_seconds += (uint32_t)parsed * 60u;
        while (*source >= '0' && *source <= '9')
            ++source;
        if (*source == ':') {
            ++source;
            parsed = pharaoh_ini_parse_integer(source);
            state->timezone_seconds += (uint32_t)parsed;
            while (*source >= '0' && *source <= '9')
                ++source;
        }
    }
    if (negative)
        state->timezone_seconds = 0u - state->timezone_seconds;

    state->calendar->daylight_enabled = (int32_t)(int8_t)*source;
    if (state->calendar->daylight_enabled != 0) {
        pharaoh_string_copy_bounded(state->daylight_name, source, 3u);
        state->daylight_name[3] = '\0';
        return;
    }
    state->daylight_name[0] = '\0';
}

typedef struct PharaohCrtTimezoneInitializeContext {
    PharaohCrtTimezoneState *state;
    const PharaohCrtTimezoneOperations *operations;
    void *user_data;
} PharaohCrtTimezoneInitializeContext;

static void initialize_timezone_callback(void *user_data)
{
    PharaohCrtTimezoneInitializeContext *context = user_data;

    pharaoh_crt_initialize_timezone(context->state, context->operations,
        context->user_data);
}

static void ensure_timezone_initialized(
    PharaohCrtTimezoneState *state,
    const PharaohCrtTimezoneOperations *operations,
    void *user_data,
    uint32_t *timezone_initialized)
{
    PharaohCrtTimezoneInitializeContext context;

    context.state = state;
    context.operations = operations;
    context.user_data = user_data;
    pharaoh_crt_initialize_timezone_once(timezone_initialized,
        initialize_timezone_callback, &context);
}

/* Complete typed C translation of Pharaoh.exe 0x00562644. */
PharaohCrtBrokenDownTime *pharaoh_crt_local_time(
    PharaohCrtTimezoneState *state,
    const PharaohCrtTimezoneOperations *operations,
    void *user_data,
    uint32_t *timezone_initialized,
    const int32_t *time_value,
    PharaohCrtBrokenDownTime *output)
{
    const int32_t seconds = *time_value;
    int32_t scratch;
    int32_t value;
    int32_t remainder;
    int32_t days;

    if (seconds < 0)
        return NULL;
    ensure_timezone_initialized(state, operations, user_data,
        timezone_initialized);

    if (seconds > 0x3f480 && seconds < 0x7ffc0b7f) {
        scratch = (int32_t)((uint32_t)seconds - state->timezone_seconds);
        pharaoh_crt_utc_breakdown(state->calendar, &scratch, output);
        if (state->calendar->daylight_enabled != 0 &&
            pharaoh_crt_is_daylight(state->calendar, output) != 0) {
            scratch = (int32_t)((uint32_t)scratch -
                (uint32_t)state->calendar->daylight_seconds);
            pharaoh_crt_utc_breakdown(state->calendar, &scratch, output);
            output->daylight = 1;
        }
        return output;
    }

    pharaoh_crt_utc_breakdown(state->calendar, &seconds, output);
    value = output->second;
    if (pharaoh_crt_is_daylight(state->calendar, output) != 0) {
        value = (int32_t)((uint32_t)value -
            (uint32_t)state->calendar->daylight_seconds);
    }
    scratch = (int32_t)((uint32_t)value - state->timezone_seconds);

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
        output->weekday = add32(output->weekday, days) % 7;
        output->day = add32(output->day, days);
    } else if (days < 0) {
        output->weekday = add32(add32(output->weekday, 7), days) % 7;
        output->day = add32(output->day, days);
        if (output->day <= 0) {
            output->year = sub32(output->year, 1);
            output->day = add32(output->day, 31);
            output->yearday = 364;
            output->month = 11;
            return output;
        }
    } else {
        return output;
    }
    output->yearday = add32(output->yearday, days);
    return output;
}

/* Complete typed C translation of Pharaoh.exe 0x00567206. The caller-owned
   frame preserves the native untouched fields read by the DST predicate. */
int32_t pharaoh_crt_make_time(
    PharaohCrtTimezoneState *state,
    const PharaohCrtTimezoneOperations *operations,
    void *user_data,
    uint32_t *timezone_initialized,
    PharaohCrtBrokenDownTime *native_frame,
    int32_t year,
    int32_t month,
    int32_t day,
    int32_t hour,
    int32_t minute,
    int32_t second,
    int32_t daylight)
{
    uint32_t year_since_1900 = (uint32_t)year - 1900u;
    uint32_t ordinal;
    uint32_t days;
    uint32_t value;
    uint32_t base;

    if ((int32_t)year_since_1900 < 70 ||
        (int32_t)year_since_1900 > 138) {
        return -1;
    }

    ordinal = (uint32_t)state->calendar->common_month_prefix[month] +
        (uint32_t)day;
    if ((year_since_1900 & 3u) == 0u && month > 2)
        ++ordinal;
    ensure_timezone_initialized(state, operations, user_data,
        timezone_initialized);

    native_frame->yearday = (int32_t)ordinal;
    native_frame->year = (int32_t)year_since_1900;
    days = year_since_1900 * 365u + ordinal +
        (uint32_t)(((int32_t)(year_since_1900 - 1u)) >> 2);
    native_frame->hour = hour;
    value = ((uint32_t)hour + days * 24u) * 60u;
    value += (uint32_t)minute;
    value = value * 60u + state->timezone_seconds;
    native_frame->month = month - 1;
    value += (uint32_t)second + 0x7c558180u;
    base = value;

    if (daylight == 1) {
        value += (uint32_t)state->calendar->daylight_seconds;
    } else if (daylight == -1 &&
        state->calendar->daylight_enabled != 0) {
        if (pharaoh_crt_is_daylight(state->calendar, native_frame) != 0)
            value = base + (uint32_t)state->calendar->daylight_seconds;
        else
            value = base;
    }
    return (int32_t)value;
}

/* Complete typed C translation of Pharaoh.exe 0x005627A4. */
int32_t pharaoh_crt_current_time(
    PharaohCrtTimezoneState *timezone,
    const PharaohCrtTimezoneOperations *timezone_operations,
    const PharaohCrtCurrentTimeOperations *clock_operations,
    void *user_data,
    uint32_t *timezone_initialized,
    PharaohCrtCurrentTimeState *state,
    PharaohCrtBrokenDownTime *native_frame,
    int32_t *output)
{
    PharaohCrtSystemTime local_time;
    PharaohCrtSystemTime system_time;
    PharaohCrtTimeZoneInformation information;
    uint32_t zone_result;
    int32_t result;

    clock_operations->get_local_time(user_data, &local_time);
    clock_operations->get_system_time(user_data, &system_time);
    if (system_time.minute != state->cached_utc.minute ||
        system_time.hour != state->cached_utc.hour ||
        system_time.day != state->cached_utc.day ||
        system_time.month != state->cached_utc.month ||
        system_time.year != state->cached_utc.year) {
        zone_result = clock_operations->get_time_zone_information(
            user_data, &information);
        if (zone_result == UINT32_MAX) {
            state->daylight = -1;
        } else if (zone_result == 2u &&
            information.daylight_date.month != 0 &&
            information.daylight_bias != 0) {
            state->daylight = 1;
        } else {
            state->daylight = 0;
        }
        state->cached_utc = system_time;
    }

    result = pharaoh_crt_make_time(timezone, timezone_operations, user_data,
        timezone_initialized, native_frame,
        local_time.year, local_time.month, local_time.day,
        local_time.hour, local_time.minute, local_time.second,
        state->daylight);
    if (output != NULL)
        *output = result;
    return result;
}
