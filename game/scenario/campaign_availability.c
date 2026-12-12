#include "pharaoh/scenario/campaign_start.h"

uint8_t pharaoh_campaign_period_open(const PharaohCampaignIndex *index,
                                     uint32_t campaign_category)
{
    if ((int32_t)campaign_category > 4) {
        return UINT8_C(1);
    }
    for (int32_t mission = 0; mission < index->count; ++mission) {
        const PharaohCampaignLink *const link = &index->records[mission].link;
        if (link->period == campaign_category && link->played != 0 &&
            pharaoh_campaign_find_mission(index, campaign_category,
                mission, 0) < 0) {
            return UINT8_C(1);
        }
    }
    return UINT8_C(0);
}

uint8_t pharaoh_campaign_any_mission_played(const PharaohCampaignIndex *index)
{
    for (int32_t mission = 0; mission < index->count; ++mission) {
        if (index->records[mission].link.played != 0) {
            return UINT8_C(1);
        }
    }
    return UINT8_C(0);
}

uint8_t pharaoh_campaign_any_period_open(const PharaohCampaignIndex *index)
{
    for (uint32_t category = 0; category < 9; ++category) {
        if (pharaoh_campaign_period_open(index, category) != 0) {
            return UINT8_C(1);
        }
    }
    return UINT8_C(0);
}

/* Complete C translation of Pharaoh.exe 0x0041B8F0; selected_link is the
 * original signed global input made explicit. */
uint8_t pharaoh_campaign_has_choices(const PharaohCampaignIndex *index,
                                     int32_t selected_link)
{
    if (selected_link < 0 || selected_link >= index->count) {
        return UINT8_C(0);
    }
    return index->records[selected_link].link.choice_count > 1 ?
        UINT8_C(1) : UINT8_C(0);
}

void pharaoh_campaign_unlock_all(PharaohCampaignIndex *index)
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
uint8_t pharaoh_mission_is_unlocked(int8_t mission_id,
    int32_t final_mission_id, uint8_t final_mission_unlocked)
{
    return mission_id != final_mission_id || final_mission_unlocked != 0u;
}
