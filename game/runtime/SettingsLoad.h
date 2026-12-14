#pragma once

#include "runtime/SettingsIni.h"
#include "scenario/CampaignStart.h"

enum {
    ScreenMetricPrimaryWidth = 0,
    SettingsMinimumRamForDefaultSpeed = 24,
    SettingsScreenWidthLow = 800,
    SettingsScreenWidthMedium = 1024
};

/* The options menu rows' selected-entry words. */
typedef struct SettingsMenuIndexes {
    int16_t *tooltipsPrimary;      /* 0x005C9022 */
    int16_t *tooltipsSecondary;    /* 0x005C9062 */
    int16_t *warnings;              /* 0x005C9032 */
    int16_t *monthlyAutosave;      /* 0x005C8FF2 */
    int16_t *pyramidSpeedup;       /* 0x005C9002 */
    int16_t *classicalNames;       /* 0x005C8FD2 */
} SettingsMenuIndexes;

typedef struct SettingsLoadContext {
    const SettingsIniOperations *iniOperations;
    const FileReadContext *files;
    void *iniUserData;
    SettingsFile *settings;
    const SettingsMenuIndexes *menuIndexes;
    CampaignStartContext campaign;
    uint32_t *startupFinalizationFlag;    /* 0x00E36C6C */
} SettingsLoadContext;

int32_t SettingsLoad(const SettingsLoadContext *context);
