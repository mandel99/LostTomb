#pragma once
#include "simulation/FloodBuild.h"
#include "simulation/FloodEnd.h"
#include "core/X87Numeric.h"
/* Explicit x87 primitive binding. Implement with the inherited native precision
   and rounding mode, including the status word for the comparison. */
typedef struct FloodSeasonNumeric {
    void *user;
    Float80 (*fromInt)(void *,int32_t);
    Float80 (*fromDouble)(void *,double);
    Float80 (*multiply)(void *,Float80,Float80);
    Float80 (*divide)(void *,Float80,Float80);
    Float80 (*subtract)(void *,Float80,Float80);
    uint8_t (*compareC0)(void *,Float80,Float80);
    int32_t (*truncate)(void *,Float80);
} FloodSeasonNumeric;
typedef struct FloodSeasonLive {
    FloodWorld *world;
    const volatile int16_t *scenarioStartYear; /* 0x007848D8 */
    const volatile int32_t *year,*month,*day,*tick; /* 0x0078D7BC/C0/C4/CC */
    const volatile double *yearScale; /* 0x00D05718 */
    volatile uint8_t *recalculate; /* 0x00EAAC2C */
    volatile int32_t *recedeTick,*lastRecedeTick,*processed; /* 0x005DF75C,0x005DF760,0x00BC9694 */
    const FloodSeasonNumeric *numeric;
    void *user;
    void (*farmWarning)(void *); /* 489510 */
    void (*beginFlood)(void *,FloodWorld *); /* 4BE490 */
    FloodEndContext *endFlood;
    void (*clearList)(void *,FloodList *); /* 4BE0D0 */
    void (*processList)(void *,FloodList *,uint32_t,int32_t,uint8_t); /* 4BD850 */
    void (*divideFault)(void *); /* x86 IDIV zero or overflow; must not return normally */
} FloodSeasonLive;
void FloodSeasonUpdateLive(const FloodSeasonLive *c); /* 004BE770 */
