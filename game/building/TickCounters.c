#include "building/TickCounters.h"

/* Complete C translation of Pharaoh.exe 0x0046A060. Field suffixes retain
   the verified native global addresses until their broader owner is typed. */
void BuildingResetMaintenanceCounters(
    BuildingMaintenanceCounters *counters)
{
    counters->fourth = 0;
    counters->third = 0;
    counters->second = 0;
    counters->first = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x00455530. */
void BuildingMaintenanceUpdateFireDirection(
    CrtRandom *random, uint32_t *fireSpreadDirection)
{
    *fireSpreadDirection = CrtRandomNext(random) & 7u;
}
