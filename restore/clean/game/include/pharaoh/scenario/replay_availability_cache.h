#ifndef PHARAOH_SCENARIO_REPLAY_AVAILABILITY_CACHE_H
#define PHARAOH_SCENARIO_REPLAY_AVAILABILITY_CACHE_H
#include "pharaoh/scenario/campaign_continue.h"
void pharaoh_mission_replay_refresh_availability(uint8_t *available, /* 0x00EA1380 */
    const PharaohMissionReplayAvailabilityState *state,
    const PharaohMissionReplayAvailabilityOperations *operations); /* 0x004EA920 */
#endif
