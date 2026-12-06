#include "pharaoh/scenario/replay_availability_cache.h"
/* 0x004EA920 */
void pharaoh_mission_replay_refresh_availability(uint8_t *available,
    const PharaohMissionReplayAvailabilityState *state,
    const PharaohMissionReplayAvailabilityOperations *operations)
{
    *available = pharaoh_mission_replay_available(state, operations);
}
