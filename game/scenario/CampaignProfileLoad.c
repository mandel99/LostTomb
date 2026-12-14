#include "scenario/CampaignProfileLoad.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum {
    ProfileBytes = 0x4a9c,
    ProfileFallbackBytes = 0x4a6c,
    ProfileUnreadTailBytes = ProfileBytes - ProfileFallbackBytes,
    ProfileStateBytes = 0x1db0,
    ProfileRecordBytes = 0x4c
};

_Static_assert(sizeof(CampaignProfileFile) == ProfileBytes,
    "campaign profile file size");
_Static_assert(offsetof(CampaignProfileFile, campaign.missionRecords) ==
        0x2cd4, "campaign profile state offset");
_Static_assert(sizeof(((Campaign *)0)->missionRecords) ==
        ProfileStateBytes, "campaign profile state size");
_Static_assert(ProfileUnreadTailBytes == 0x30,
    "campaign profile fallback tail size");
_Static_assert(sizeof(((Campaign *)0)->missionRecords[0]) ==
        ProfileRecordBytes &&
    offsetof(CampaignMissionRecord, used) == 0x48,
    "campaign profile completion field offset");

uint8_t CampaignProfileLoad(Campaign *campaign,
    const CampaignProfileFileOps *files,
    uint16_t suffix[CampaignProfileSuffixWords],
    const char *path)
{
    CampaignProfileFile profile;
    void *file;
    uint32_t readCount;

    (void)CampaignInitialize(&profile.campaign);
    memset(suffix, 0,
        CampaignProfileSuffixWords * sizeof(suffix[0]));
    file = files->open(path, files->readMode);
    if (file == NULL) return 0;

    readCount = files->read(&profile, ProfileBytes, 1, file);
    if (readCount == 0) {
        /* An older profile has no suffix; the suffix stays zero. */
        (void)files->seek(file, 0, 0);
        readCount = files->read(&profile, ProfileFallbackBytes, 1, file);
    } else {
        memcpy(suffix, profile.suffix,
            CampaignProfileSuffixWords * sizeof(suffix[0]));
    }
    (void)files->close(file);
    if (readCount != 1) return 0;

    /* The native copies the saved path unbounded, like strcpy. */
    memcpy(campaign->savedGamePath, profile.campaign.savedGamePath,
        strlen(profile.campaign.savedGamePath) + 1);
    memcpy(campaign->missionRecords, profile.campaign.missionRecords,
        ProfileStateBytes);
    for (int32_t index = 0; index < campaign->missionNameCount; ++index) {
        campaign->index.records[index].link.played =
            (uint8_t)(campaign->missionRecords[index].used != 0);
    }
    return 1;
}

uint8_t CampaignProfileSave(const Campaign *campaign,
    const CampaignProfileFileOps *files, const char *path)
{
    void *const file = files->open(path, files->writeMode);
    uint32_t written;

    if (file == NULL) return 0;
    written = files->write(campaign, ProfileBytes, 1, file);
    (void)files->close(file);
    return written == 1;
}
