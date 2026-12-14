#pragma once

#include "runtime/SettingsIni.h"

#include <stddef.h>
#include <stdint.h>

enum {
    CampaignIndexCapacity = 100,
    CampaignRecordBytes = 64,
    CampaignCityStateStrideBytes = 0x49d8,
    CampaignCityStateStrideWords = 0x1276
};

typedef struct CampaignChoice {
    int32_t x;
    int32_t y;
    int16_t textId;
    uint8_t pathId;
    uint8_t reserved;
} CampaignChoice;

typedef struct CampaignLink {
    uint8_t period;
    uint8_t pathId;
    uint8_t mergeIds[5];
    uint8_t mergeCount;
    int32_t introId;
    int32_t missionId;
    int32_t transitionTextId;
    int32_t reserved1;
    int32_t textId;
    int32_t backgroundId;
    CampaignChoice choices[2];
    int32_t choiceCount;
    uint8_t played;
    uint8_t reserved2[3];
} CampaignLink;

typedef union CampaignRecord {
    uint8_t bytes[CampaignRecordBytes];
    CampaignLink link;
} CampaignRecord;

typedef struct CampaignIndex {
    CampaignRecord records[CampaignIndexCapacity];
    int32_t count;
} CampaignIndex;

_Static_assert(offsetof(CampaignIndex, count) == 0x1900,
               "campaign index count offset");
_Static_assert(sizeof(CampaignChoice) == 0x0c,
               "campaign choice layout");
_Static_assert(sizeof(CampaignLink) == CampaignRecordBytes,
               "campaign link layout");
_Static_assert(offsetof(CampaignLink, choices) == 0x20 &&
               offsetof(CampaignLink, choiceCount) == 0x38 &&
               offsetof(CampaignLink, played) == 0x3c,
               "campaign link native field offsets");
_Static_assert(CampaignCityStateStrideWords * sizeof(uint32_t) ==
               CampaignCityStateStrideBytes,
               "campaign city-state byte and word stride");

typedef struct CampaignStartContext {
    const CampaignIndex *index;            /* 0x006FDD08 */
    const int32_t *startingFavorByDifficulty;  /* 0x005D1988 */
    SettingsFile *settings;                /* 0x00E38E58 */
    uint32_t *cityStateWords;                   /* 0x00EA5CC0 */
    uint32_t cityStateSlot;                     /* 0x00EAAC28 */
    uint8_t *campaignStatus;                     /* 0x007027A4 */
} CampaignStartContext;

/* Complete typed translation of native 0x0041B920. */
int32_t CampaignFindMission(const CampaignIndex *index,
                                      uint32_t campaignCategory,
                                      int32_t previousIndex,
                                      int32_t choiceIndex);
/* Complete typed C translation of native 0x0041B9D0. */
int32_t CampaignLinkOfMission(const CampaignIndex *index,
                                         int32_t missionId);
/* Complete typed translations of native 0x0041BA20, 0x0041BA80 and
   0x0041BAB0. */
uint8_t CampaignPeriodOpen(const CampaignIndex *index,
                                     uint32_t campaignCategory);
uint8_t CampaignAnyMissionPlayed(const CampaignIndex *index);
uint8_t CampaignAnyPeriodOpen(const CampaignIndex *index);
/* Complete typed C translation of native 0x0041B8F0. The native receiver is
   the campaign index and the selected link is the signed settings byte. */
uint8_t CampaignHasChoices(const CampaignIndex *index,
                                     int32_t selectedLink);
/* Complete typed C translation of native 0x0041BAE0. */
void CampaignUnlockAll(CampaignIndex *index);
uint8_t MissionIsUnlocked(int8_t missionId,
    int32_t finalMissionId, uint8_t finalMissionUnlocked);
void SettingsStartCampaign(
    const CampaignStartContext *context, int8_t campaignCategory);
