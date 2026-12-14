#pragma once

#include <stdint.h>

enum {
    ScenarioMetadataBytes = 1592,
    ScenarioEventsBytes = 18628
};

typedef struct ScenarioPreview {
    uint8_t metadata[ScenarioMetadataBytes];
    uint8_t events[ScenarioEventsBytes];
    int32_t version;
    uint8_t valid;
} ScenarioPreview;

/* State-0x3D portion of native 0x004D5820/0x004D4AE0. Returns zero on
   success, matching 0x004D5820. */
int32_t ScenarioPreviewLoadMap(
    ScenarioPreview *preview, const char *path);

/* State-0x3D portion of native 0x004D58B0/0x004D41E0. Returns one on
   success, matching 0x004D58B0. */
int32_t ScenarioPreviewLoadCampaignMission(
    ScenarioPreview *preview, const char *packagePath,
    int32_t missionId);
