#pragma once

#include "scenario/CampaignFile.h"

#include <stdint.h>

enum { CampaignProfileSuffixWords = 12 };

/* The profile file: the campaign followed by its 12-word suffix. */
typedef struct CampaignProfileFile {
    Campaign campaign;
    uint16_t suffix[CampaignProfileSuffixWords];
} CampaignProfileFile;

/* The CRT file calls of the profile load and save. */
typedef struct CampaignProfileFileOps {
    const char *readMode;                               /* 0x005763BC */
    const char *writeMode;                              /* 0x0057C280 */
    void *(*open)(const char *path, const char *mode);   /* 0x00561A0A */
    uint32_t (*read)(CampaignProfileFile *profile, uint32_t size,
                     uint32_t count, void *file);        /* 0x00561CA1 */
    uint32_t (*write)(const void *data, uint32_t size, uint32_t count,
                      void *file);                       /* 0x00561F5F */
    int32_t (*seek)(void *file, int32_t offset, int32_t origin); /* 0x00561EA4 */
    int32_t (*close)(void *file);                        /* 0x00561994 */
} CampaignProfileFileOps;

/* Native player-profile loader 0x0041B680 (thiscall on the campaign
   0x006FDD08). Reads the 0x4a9c-byte profile, or the older 0x4a6c-byte
   profile without the suffix, then copies the saved-game path and the mission
   records into the campaign. The suffix is the 12 words after the campaign. */
uint8_t CampaignProfileLoad(Campaign *campaign,
    const CampaignProfileFileOps *files,
    uint16_t suffix[CampaignProfileSuffixWords],
    const char *path);

/* Native 0x0041B8A0 (thiscall on the campaign 0x006FDD08): write the
   0x4a9c-byte profile, the campaign followed by its 12-word suffix, as one
   block. Returns 1 when the block was written. */
uint8_t CampaignProfileSave(const Campaign *campaign,
    const CampaignProfileFileOps *files, const char *path);
