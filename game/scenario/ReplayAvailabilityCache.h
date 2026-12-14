#pragma once
#include "scenario/CampaignContinue.h"
void MissionReplayRefreshAvailability(uint8_t *available, /* 0x00EA1380 */
    const MissionReplayAvailabilityState *state,
    const MissionReplayAvailabilityOperations *operations); /* 0x004EA920 */
