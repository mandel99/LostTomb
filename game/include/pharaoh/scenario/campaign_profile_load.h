#ifndef PHARAOH_SCENARIO_CAMPAIGN_PROFILE_LOAD_H
#define PHARAOH_SCENARIO_CAMPAIGN_PROFILE_LOAD_H

#include "pharaoh/runtime/file_loading.h"
#include "pharaoh/scenario/campaign_file.h"

#include <stdint.h>

enum { PHARAOH_CAMPAIGN_PROFILE_SUFFIX_WORDS = 12 };

/* Native player-profile loader 0x0041B680. */
uint8_t pharaoh_campaign_profile_load(const PharaohFileReadContext *files,
    PharaohCampaign *campaign,
    uint16_t suffix[PHARAOH_CAMPAIGN_PROFILE_SUFFIX_WORDS],
    const char *path);

/* The CRT file calls of the profile save. */
typedef struct PharaohCampaignProfileFileOps {
    const char *mode;                                    /* 0x0057C280 */
    void *(*open)(const char *path, const char *mode);   /* 0x00561A0A */
    uint32_t (*write)(const void *data, uint32_t size, uint32_t count,
                      void *file);                       /* 0x00561F5F */
    int32_t (*close)(void *file);                        /* 0x00561994 */
} PharaohCampaignProfileFileOps;

/* Native 0x0041B8A0 (thiscall on the campaign 0x006FDD08): write the
   0x4a9c-byte profile, the campaign followed by its 12-word suffix, as one
   block. Returns 1 when the block was written. */
uint8_t pharaoh_campaign_profile_save(const PharaohCampaign *campaign,
    const PharaohCampaignProfileFileOps *files, const char *path);

#endif
