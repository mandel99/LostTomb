#pragma once

#include <stdint.h>

typedef struct FloodplainSettings {
    int32_t initialSeason;
    int32_t initialDuration;
    int32_t initialQuality;
    int32_t season;
    int32_t duration;
    int32_t quality;
    int32_t reserved;
    int32_t nextQuality;
    int32_t lastQuality;
} FloodplainSettings;

void FloodplainSettingsSetDefaults(FloodplainSettings *settings);
void FloodplainSettingsInitialize(FloodplainSettings *settings);
void FloodplainSettingsResetSeason(FloodplainSettings *settings);
void FloodplainSettingsResetNextQuality(
    FloodplainSettings *settings);
