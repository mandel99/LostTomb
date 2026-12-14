#include "building/TickCounters.h"

/* Complete C translation of Pharaoh.exe 0x0046A060. Field suffixes retain
   the verified native global addresses until their broader owner is typed. */
void BuildingResetTick47Counters(
    BuildingTick47Counters *counters)
{
    counters->counterE0 = 0;
    counters->counterDc = 0;
    counters->counterCc = 0;
    counters->counterC8 = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x00455530. */
void BuildingMaintenanceUpdateFireDirection(
    CrtRandom *random, uint32_t *fireSpreadDirection)
{
    *fireSpreadDirection = CrtRandomNext(random) & 7u;
}
