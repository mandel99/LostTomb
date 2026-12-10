#ifndef PHARAOH_FLOOD_SEASON_LIVE_H
#define PHARAOH_FLOOD_SEASON_LIVE_H
#include "pharaoh/simulation/flood_build.h"
#include "pharaoh/simulation/flood_end.h"
#include "pharaoh/core/x87_numeric.h"
/* Explicit x87 primitive binding. Implement with the inherited native precision
   and rounding mode, including the status word for the comparison. */
typedef struct PharaohFloodSeasonNumeric {
    void *user;
    PharaohFloat80 (*from_int)(void *,int32_t);
    PharaohFloat80 (*from_double)(void *,double);
    PharaohFloat80 (*multiply)(void *,PharaohFloat80,PharaohFloat80);
    PharaohFloat80 (*divide)(void *,PharaohFloat80,PharaohFloat80);
    PharaohFloat80 (*subtract)(void *,PharaohFloat80,PharaohFloat80);
    uint8_t (*compare_c0)(void *,PharaohFloat80,PharaohFloat80);
    int32_t (*truncate)(void *,PharaohFloat80);
} PharaohFloodSeasonNumeric;
typedef struct PharaohFloodSeasonLive {
    PharaohFloodWorld *world;
    const volatile int16_t *scenario_start_year; /* 0x007848D8 */
    const volatile int32_t *year,*month,*day,*tick; /* 0x0078D7BC/C0/C4/CC */
    const volatile double *year_scale; /* 0x00D05718 */
    volatile uint8_t *recalculate; /* 0x00EAAC2C */
    volatile int32_t *recede_tick,*last_recede_tick,*processed; /* 0x005DF75C,0x005DF760,0x00BC9694 */
    const PharaohFloodSeasonNumeric *numeric;
    void *user;
    void (*farm_warning)(void *); /* 489510 */
    void (*begin_flood)(void *,PharaohFloodWorld *); /* 4BE490 */
    PharaohFloodEndContext *end_flood;
    void (*clear_list)(void *,PharaohFloodList *); /* 4BE0D0 */
    void (*process_list)(void *,PharaohFloodList *,uint32_t,int32_t,uint8_t); /* 4BD850 */
    void (*divide_fault)(void *); /* x86 IDIV zero or overflow; must not return normally */
} PharaohFloodSeasonLive;
void pharaoh_flood_season_update_live(const PharaohFloodSeasonLive *c); /* 004BE770 */
#endif
