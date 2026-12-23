#include "scenario/CampaignStart.h"


int32_t CampaignFindMission(const CampaignIndex *index,
                                      uint32_t campaignCategory,
                                      int32_t previousIndex,
                                      int32_t choiceIndex)
{
    uint8_t targetCategory = 0;
    if (previousIndex >= 0) {
        if (index->count <= previousIndex) {
            return -1;
        }

        const CampaignLink *previous = &index->records[previousIndex].link;
        if (previous->choiceCount > 0) {
            targetCategory = previous->choices[choiceIndex].pathId;
        } else {
            targetCategory = previous->pathId;
        }
    } else {
        previousIndex = -1;
    }

    for (int32_t candidate = previousIndex + 1;
         candidate < index->count; ++candidate) {
        const CampaignLink *link = &index->records[candidate].link;
        /* Native reads mergeCount BYTEs from mergeIds without a clamp. */
        const uint8_t *mergeIds = index->records[candidate].bytes +
            offsetof(CampaignLink, mergeIds);
        if (link->period != campaignCategory) {
            continue;
        }
        if (link->pathId == 0 || link->pathId == targetCategory) {
            return candidate;
        }
        for (uint32_t alternate = 0; alternate < link->mergeCount; ++alternate) {
            if (mergeIds[alternate] == targetCategory) {
                return candidate;
            }
        }
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0041B9D0. */
int32_t CampaignLinkOfMission(const CampaignIndex *index,
                                         int32_t missionId)
{
    for (int32_t link = 0; link < index->count; ++link) {
        if (index->records[link].link.missionId == missionId) return link;
    }
    return -1;
}

void SettingsStartCampaign(
    const CampaignStartContext *context, int8_t campaignCategory)
{
    SettingsFile *settings = context->settings;
    settings->startingFavor =
        context->startingFavorByDifficulty[settings->difficulty];
    settings->campaign = (uint8_t)campaignCategory;
    settings->personalSavingsLastMission = 0;
    settings->currentMissionId = 0;
    const uint32_t cityStateOffset = context->cityStateSlot *
        CampaignCityStateStrideWords;
    context->cityStateWords[cityStateOffset] = 0;

    const int32_t selected = CampaignFindMission(context->index,
        (uint32_t)(int32_t)campaignCategory, -1, 0);
    settings->campaignLink = (int8_t)(uint8_t)selected;
    const int32_t selectedIndex = settings->campaignLink;
    if (selectedIndex >= 0 && selectedIndex < context->index->count) {
        *context->campaignStatus = 0;
        settings->missionId = (int8_t)
            (uint8_t)context->index->records[selectedIndex].link.missionId;
    } else {
        settings->missionId = 0;
        *context->campaignStatus = 0;
    }
    settings->previousCampaignLink = 0xff;
}
