#include "pharaoh/building/tick_counters.h"

/* Complete C translation of Pharaoh.exe 0x0046A060. Field suffixes retain
   the verified native global addresses until their broader owner is typed. */
void pharaoh_building_reset_tick47_counters(
    PharaohBuildingTick47Counters *counters)
{
    counters->counter_e0 = 0;
    counters->counter_dc = 0;
    counters->counter_cc = 0;
    counters->counter_c8 = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x00455530. */
void pharaoh_building_maintenance_update_fire_direction(
    PharaohCrtRandom *random, uint32_t *fire_spread_direction)
{
    *fire_spread_direction = pharaoh_crt_random_next(random) & 7u;
}
