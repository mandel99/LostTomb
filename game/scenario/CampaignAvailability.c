#include "scenario/CampaignStart.h"

uint8_t CampaignPeriodOpen(const CampaignIndex *index,
                                     uint32_t campaignCategory)
{
    if ((int32_t)campaignCategory > 4) {
        return UINT8_C(1);
    }
    for (int32_t mission = 0; mission < index->count; ++mission) {
        const CampaignLink *const link = &index->records[mission].link;
        if (link->period == campaignCategory && link->played != 0 &&
            CampaignFindMission(index, campaignCategory,
                mission, 0) < 0) {
            return UINT8_C(1);
        }
    }
    return UINT8_C(0);
}

uint8_t CampaignAnyMissionPlayed(const CampaignIndex *index)
{
    for (int32_t mission = 0; mission < index->count; ++mission) {
        if (index->records[mission].link.played != 0) {
            return UINT8_C(1);
        }
    }
    return UINT8_C(0);
}

uint8_t CampaignAnyPeriodOpen(const CampaignIndex *index)
{
    for (uint32_t category = 0; category < 9; ++category) {
        if (CampaignPeriodOpen(index, category) != 0) {
            return UINT8_C(1);
        }
    }
    return UINT8_C(0);
}

/* Complete C translation of Pharaoh.exe 0x0041B8F0; selectedLink is the
 * original signed global input made explicit. */
uint8_t CampaignHasChoices(const CampaignIndex *index,
                                     int32_t selectedLink)
{
    if (selectedLink < 0 || selectedLink >= index->count) {
        return UINT8_C(0);
    }
    return index->records[selectedLink].link.choiceCount > 1 ?
        UINT8_C(1) : UINT8_C(0);
}

void CampaignUnlockAll(CampaignIndex *index)
{
    int32_t mission = 0;
    if (index->count <= 0) return;
    do {
        index->records[mission].link.played = 1;
        ++mission;
    } while (mission < index->count);
}

/* Complete logical-result translation of Pharaoh.exe 0x00403EF0. Native
 * callers consume AL; unrelated upper EAX bits are not exposed as state. */
uint8_t MissionIsUnlocked(int8_t missionId,
    int32_t finalMissionId, uint8_t finalMissionUnlocked)
{
    return missionId != finalMissionId || finalMissionUnlocked != 0u;
}
