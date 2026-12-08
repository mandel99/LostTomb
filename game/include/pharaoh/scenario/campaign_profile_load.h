#ifndef PHARAOH_SCENARIO_CAMPAIGN_PROFILE_LOAD_H
#define PHARAOH_SCENARIO_CAMPAIGN_PROFILE_LOAD_H

#include "pharaoh/scenario/campaign_file.h"

#include <stdint.h>

enum { PHARAOH_CAMPAIGN_PROFILE_SUFFIX_WORDS = 12 };

/* The profile file: the campaign followed by its 12-word suffix. */
typedef struct PharaohCampaignProfileFile {
    PharaohCampaign campaign;
    uint16_t suffix[PHARAOH_CAMPAIGN_PROFILE_SUFFIX_WORDS];
} PharaohCampaignProfileFile;

/* The CRT file calls of the profile load and save. */
typedef struct PharaohCampaignProfileFileOps {
    const char *read_mode;                               /* 0x005763BC */
    const char *write_mode;                              /* 0x0057C280 */
    void *(*open)(const char *path, const char *mode);   /* 0x00561A0A */
    uint32_t (*read)(PharaohCampaignProfileFile *profile, uint32_t size,
                     uint32_t count, void *file);        /* 0x00561CA1 */
    uint32_t (*write)(const void *data, uint32_t size, uint32_t count,
                      void *file);                       /* 0x00561F5F */
    int32_t (*seek)(void *file, int32_t offset, int32_t origin); /* 0x00561EA4 */
    int32_t (*close)(void *file);                        /* 0x00561994 */
} PharaohCampaignProfileFileOps;

/* Native player-profile loader 0x0041B680 (thiscall on the campaign
   0x006FDD08). Reads the 0x4a9c-byte profile, or the older 0x4a6c-byte
   profile without the suffix, then copies the saved-game path and the mission
   records into the campaign. The suffix is the 12 words after the campaign. */
uint8_t pharaoh_campaign_profile_load(PharaohCampaign *campaign,
    const PharaohCampaignProfileFileOps *files,
    uint16_t suffix[PHARAOH_CAMPAIGN_PROFILE_SUFFIX_WORDS],
    const char *path);

/* Native 0x0041B8A0 (thiscall on the campaign 0x006FDD08): write the
   0x4a9c-byte profile, the campaign followed by its 12-word suffix, as one
   block. Returns 1 when the block was written. */
uint8_t pharaoh_campaign_profile_save(const PharaohCampaign *campaign,
    const PharaohCampaignProfileFileOps *files, const char *path);

#endif
