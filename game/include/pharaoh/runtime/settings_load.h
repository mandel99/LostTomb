#ifndef PHARAOH_RUNTIME_SETTINGS_LOAD_H
#define PHARAOH_RUNTIME_SETTINGS_LOAD_H

#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/scenario/campaign_start.h"

enum {
    PHARAOH_SCREEN_METRIC_PRIMARY_WIDTH = 0,
    PHARAOH_SETTINGS_MINIMUM_RAM_FOR_DEFAULT_SPEED = 24,
    PHARAOH_SETTINGS_SCREEN_WIDTH_LOW = 800,
    PHARAOH_SETTINGS_SCREEN_WIDTH_MEDIUM = 1024
};

/* The options menu rows' selected-entry words. */
typedef struct PharaohSettingsMenuIndexes {
    int16_t *tooltips_primary;      /* 0x005C9022 */
    int16_t *tooltips_secondary;    /* 0x005C9062 */
    int16_t *warnings;              /* 0x005C9032 */
    int16_t *monthly_autosave;      /* 0x005C8FF2 */
    int16_t *pyramid_speedup;       /* 0x005C9002 */
    int16_t *classical_names;       /* 0x005C8FD2 */
} PharaohSettingsMenuIndexes;

typedef struct PharaohSettingsLoadContext {
    const PharaohSettingsIniOperations *ini_operations;
    const PharaohFileReadContext *files;
    void *ini_user_data;
    PharaohSettingsFile *settings;
    const PharaohSettingsMenuIndexes *menu_indexes;
    PharaohCampaignStartContext campaign;
    uint32_t *startup_finalization_flag;    /* 0x00E36C6C */
} PharaohSettingsLoadContext;

int32_t pharaoh_settings_load(const PharaohSettingsLoadContext *context);

#endif
