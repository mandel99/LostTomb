#include "scenario/ReplayAvailabilityCache.h"
/* 0x004EA920 */
void MissionReplayRefreshAvailability(uint8_t *available,
    const MissionReplayAvailabilityState *state,
    const MissionReplayAvailabilityOperations *operations)
{
    *available = MissionReplayAvailable(state, operations);
}
