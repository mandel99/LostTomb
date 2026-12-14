#include "scenario/MissionRecords.h"

#include <stddef.h>

_Static_assert(sizeof(MissionLegionRecord) == 12,
    "mission legion record size");
_Static_assert(sizeof(MissionCarryRecords) == 40,
    "mission carry record size");
_Static_assert(sizeof(MissionRecordsState) == 80 &&
    offsetof(MissionRecordsState, started) == 0x28,
    "mission records state layout");

static void ResetLegions(MissionCarryRecords *records)
{
    for (int32_t i = 0; i < MissionLegionKinds; ++i) {
        records->legions[i].legionId = MissionLegionNone;
        records->legions[i].experience = -1;
        records->legions[i].soldiers = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004D3C40. */
void MissionRecordsReset(MissionRecordsState *state)
{
    state->started.savings = 0;
    ResetLegions(&state->started);
    ResetLegions(&state->finished);
}
