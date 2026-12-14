#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct CrtBrokenDownTime {
    int32_t second;
    int32_t minute;
    int32_t hour;
    int32_t day;
    int32_t month;
    int32_t year;
    int32_t weekday;
    int32_t yearday;
    int32_t daylight;
} CrtBrokenDownTime;

typedef struct CrtDstTransition {
    int32_t year;
    int32_t yearday;
    int32_t milliseconds;
} CrtDstTransition;

typedef struct CrtSystemTimeRule {
    uint16_t year;
    uint16_t month;
    uint16_t weekday;
    uint16_t day;
    uint16_t hour;
    uint16_t minute;
    uint16_t second;
    uint16_t millisecond;
} CrtSystemTimeRule;

typedef CrtSystemTimeRule CrtSystemTime;

typedef struct CrtTimeZoneInformation {
    int32_t bias;
    uint16_t standardName[32];
    CrtSystemTimeRule standardDate;
    int32_t standardBias;
    uint16_t daylightName[32];
    CrtSystemTimeRule daylightDate;
    int32_t daylightBias;
} CrtTimeZoneInformation;

typedef struct CrtCalendarState {
    const int32_t *commonMonthPrefix; /* 0x00605360 */
    const int32_t *leapMonthPrefix; /* 0x0060532C */
    const int32_t *commonMonthEnd; /* 0x00605364 */
    const int32_t *leapMonthEnd; /* 0x00605330 */
    int32_t daylightSeconds; /* 0x00604E80 */
    int32_t daylightEnabled; /* 0x00604E7C */
    int32_t timezoneFromOs; /* 0x012664B0 */
    const CrtSystemTimeRule *daylightRule; /* 0x01266550 */
    const CrtSystemTimeRule *standardRule; /* 0x012664FC */
    CrtDstTransition *dstStart; /* 0x00604F10 */
    CrtDstTransition *dstEnd; /* 0x00604F20 */
} CrtCalendarState;

typedef void (*CrtTimezoneInitializer)(void *userData);

typedef struct CrtTimezoneState {
    CrtCalendarState *calendar;
    uint32_t timezoneSeconds; /* 0x00604E78 */
    uint32_t cacheA;
    uint32_t cacheB;
    uint32_t localeCodepage;
    char *standardName;
    char *daylightName;
    CrtTimeZoneInformation *information;
    char *cachedTz;
} CrtTimezoneState;

typedef struct CrtTimezoneOperations {
    const char *(*getEnvironment)(void *userData, const char *name);
    uint32_t (*getTimeZoneInformation)(
        void *userData, CrtTimeZoneInformation *information);
    int32_t (*wideCharToMultibyte)(void *userData,
        uint32_t codePage, uint32_t flags, const uint16_t *source,
        int32_t sourceCount, char *destination, int32_t capacity,
        int32_t *usedDefault);
    void *(*allocate)(void *userData, size_t byteCount);
    void (*release)(void *userData, void *allocation);
} CrtTimezoneOperations;

/* Native block 0x012663E8. The DWORD 0x012663EC has no reference in the
   executable; it only keeps cachedUtc at its native address 0x012663F0. */
typedef struct CrtCurrentTimeState {
    int32_t daylight;                /* 0x012663E8 */
    uint32_t unreferenced04;        /* 0x012663EC */
    CrtSystemTime cachedUtc; /* 0x012663F0 */
} CrtCurrentTimeState;

typedef struct CrtCurrentTimeOperations {
    void (*getLocalTime)(void *userData, CrtSystemTime *time); /* 0x0056F094 */
    void (*getSystemTime)(void *userData, CrtSystemTime *time); /* 0x0056F09C */
    uint32_t (*getTimeZoneInformation)(
        void *userData, CrtTimeZoneInformation *information); /* 0x0056F08C */
} CrtCurrentTimeOperations;

_Static_assert(sizeof(CrtDstTransition) == 12,
    "native CRT DST transition size");
_Static_assert(sizeof(CrtBrokenDownTime) == 36,
    "native CRT broken-down time size");
_Static_assert(sizeof(CrtSystemTimeRule) == 16,
    "native SYSTEMTIME rule size");
_Static_assert(sizeof(CrtTimeZoneInformation) == 172,
    "native TIME_ZONE_INFORMATION size");

/* Native entry 0x00566FCD. */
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
    int32_t millisecond);
CrtBrokenDownTime *CrtUtcBreakdown(
    const CrtCalendarState *state,
    const int32_t *timeValue,
    CrtBrokenDownTime *output);
uint32_t CrtIsDaylight(
    CrtCalendarState *state,
    const CrtBrokenDownTime *time);
void CrtInitializeTimezoneOnce(
    uint32_t *initialized,
    CrtTimezoneInitializer initialize,
    void *userData);
void CrtInitializeTimezone(
    CrtTimezoneState *state,
    const CrtTimezoneOperations *operations,
    void *userData);
CrtBrokenDownTime *CrtLocalTime(
    CrtTimezoneState *state,
    const CrtTimezoneOperations *operations,
    void *userData,
    uint32_t *timezoneInitialized,
    const int32_t *timeValue,
    CrtBrokenDownTime *output);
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
    int32_t daylight);
int32_t CrtCurrentTime(
    CrtTimezoneState *timezone,
    const CrtTimezoneOperations *timezoneOperations,
    const CrtCurrentTimeOperations *clockOperations,
    void *userData,
    uint32_t *timezoneInitialized,
    CrtCurrentTimeState *state,
    CrtBrokenDownTime *nativeFrame,
    int32_t *output);
