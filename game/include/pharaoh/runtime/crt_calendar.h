#ifndef PHARAOH_RUNTIME_CRT_CALENDAR_H
#define PHARAOH_RUNTIME_CRT_CALENDAR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct PharaohCrtBrokenDownTime {
    int32_t second;
    int32_t minute;
    int32_t hour;
    int32_t day;
    int32_t month;
    int32_t year;
    int32_t weekday;
    int32_t yearday;
    int32_t daylight;
} PharaohCrtBrokenDownTime;

typedef struct PharaohCrtDstTransition {
    int32_t year;
    int32_t yearday;
    int32_t milliseconds;
} PharaohCrtDstTransition;

typedef struct PharaohCrtSystemTimeRule {
    uint16_t year;
    uint16_t month;
    uint16_t weekday;
    uint16_t day;
    uint16_t hour;
    uint16_t minute;
    uint16_t second;
    uint16_t millisecond;
} PharaohCrtSystemTimeRule;

typedef PharaohCrtSystemTimeRule PharaohCrtSystemTime;

typedef struct PharaohCrtTimeZoneInformation {
    int32_t bias;
    uint16_t standard_name[32];
    PharaohCrtSystemTimeRule standard_date;
    int32_t standard_bias;
    uint16_t daylight_name[32];
    PharaohCrtSystemTimeRule daylight_date;
    int32_t daylight_bias;
} PharaohCrtTimeZoneInformation;

typedef struct PharaohCrtCalendarState {
    const int32_t *common_month_prefix; /* 0x00605360 */
    const int32_t *leap_month_prefix; /* 0x0060532C */
    const int32_t *common_month_end; /* 0x00605364 */
    const int32_t *leap_month_end; /* 0x00605330 */
    int32_t daylight_seconds; /* 0x00604E80 */
    int32_t daylight_enabled; /* 0x00604E7C */
    int32_t timezone_from_os; /* 0x012664B0 */
    const PharaohCrtSystemTimeRule *daylight_rule; /* 0x01266550 */
    const PharaohCrtSystemTimeRule *standard_rule; /* 0x012664FC */
    PharaohCrtDstTransition *dst_start; /* 0x00604F10 */
    PharaohCrtDstTransition *dst_end; /* 0x00604F20 */
} PharaohCrtCalendarState;

typedef void (*PharaohCrtTimezoneInitializer)(void *user_data);

typedef struct PharaohCrtTimezoneState {
    PharaohCrtCalendarState *calendar;
    uint32_t timezone_seconds; /* 0x00604E78 */
    uint32_t cache_a;
    uint32_t cache_b;
    uint32_t locale_codepage;
    char *standard_name;
    char *daylight_name;
    PharaohCrtTimeZoneInformation *information;
    char *cached_tz;
} PharaohCrtTimezoneState;

typedef struct PharaohCrtTimezoneOperations {
    const char *(*get_environment)(void *user_data, const char *name);
    uint32_t (*get_time_zone_information)(
        void *user_data, PharaohCrtTimeZoneInformation *information);
    int32_t (*wide_char_to_multibyte)(void *user_data,
        uint32_t code_page, uint32_t flags, const uint16_t *source,
        int32_t source_count, char *destination, int32_t capacity,
        int32_t *used_default);
    void *(*allocate)(void *user_data, size_t byte_count);
    void (*release)(void *user_data, void *allocation);
} PharaohCrtTimezoneOperations;

/* Native block 0x012663E8. The DWORD 0x012663EC has no reference in the
   executable; it only keeps cached_utc at its native address 0x012663F0. */
typedef struct PharaohCrtCurrentTimeState {
    int32_t daylight;                /* 0x012663E8 */
    uint32_t unreferenced_04;        /* 0x012663EC */
    PharaohCrtSystemTime cached_utc; /* 0x012663F0 */
} PharaohCrtCurrentTimeState;

typedef struct PharaohCrtCurrentTimeOperations {
    void (*get_local_time)(void *user_data, PharaohCrtSystemTime *time); /* 0x0056F094 */
    void (*get_system_time)(void *user_data, PharaohCrtSystemTime *time); /* 0x0056F09C */
    uint32_t (*get_time_zone_information)(
        void *user_data, PharaohCrtTimeZoneInformation *information); /* 0x0056F08C */
} PharaohCrtCurrentTimeOperations;

_Static_assert(sizeof(PharaohCrtDstTransition) == 12,
    "native CRT DST transition size");
_Static_assert(sizeof(PharaohCrtBrokenDownTime) == 36,
    "native CRT broken-down time size");
_Static_assert(sizeof(PharaohCrtSystemTimeRule) == 16,
    "native SYSTEMTIME rule size");
_Static_assert(sizeof(PharaohCrtTimeZoneInformation) == 172,
    "native TIME_ZONE_INFORMATION size");

/* Native entry 0x00566FCD. */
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
    int32_t millisecond);
PharaohCrtBrokenDownTime *pharaoh_crt_utc_breakdown(
    const PharaohCrtCalendarState *state,
    const int32_t *time_value,
    PharaohCrtBrokenDownTime *output);
uint32_t pharaoh_crt_is_daylight(
    PharaohCrtCalendarState *state,
    const PharaohCrtBrokenDownTime *time);
void pharaoh_crt_initialize_timezone_once(
    uint32_t *initialized,
    PharaohCrtTimezoneInitializer initialize,
    void *user_data);
void pharaoh_crt_initialize_timezone(
    PharaohCrtTimezoneState *state,
    const PharaohCrtTimezoneOperations *operations,
    void *user_data);
PharaohCrtBrokenDownTime *pharaoh_crt_local_time(
    PharaohCrtTimezoneState *state,
    const PharaohCrtTimezoneOperations *operations,
    void *user_data,
    uint32_t *timezone_initialized,
    const int32_t *time_value,
    PharaohCrtBrokenDownTime *output);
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
    int32_t daylight);
int32_t pharaoh_crt_current_time(
    PharaohCrtTimezoneState *timezone,
    const PharaohCrtTimezoneOperations *timezone_operations,
    const PharaohCrtCurrentTimeOperations *clock_operations,
    void *user_data,
    uint32_t *timezone_initialized,
    PharaohCrtCurrentTimeState *state,
    PharaohCrtBrokenDownTime *native_frame,
    int32_t *output);

#endif
