/* Mission completion record in the player profile. */
#include "pharaoh/scenario/mission_result_record.h"

#include "pharaoh/scenario/player_record.h"
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(PharaohMissionResultRecord) == 0x4c &&
    offsetof(PharaohMissionResultRecord, culture) == 0x28 &&
    offsetof(PharaohMissionResultRecord, completed) == 0x48, "native mission result record");


void pharaoh_mission_result_record(const PharaohMissionResultContext *c, int32_t mission,
    int32_t rank, int32_t score_value, int32_t months)
{
    const PharaohScenarioPlayerRuntime *p =
        (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
    PharaohMissionResultRecord *r = &c->records[mission];

    r->culture = p->culture_rating;
    r->monuments = (int32_t)p->difficulty; /* native stores the difficulty here */
    r->treasury = p->treasury;
    r->population = p->population;
    r->kingdom = p->kingdom_rating;
    r->mission = mission;
    r->completed = 1;
    r->rank = rank;
    /* Native unbounded strcpy of the player name. */
    memcpy(r->player_name, c->player_name, strlen(c->player_name) + 1);
    r->prosperity = p->prosperity_rating;
    r->score_value = score_value;
    r->months = months;
    (void)c->save_profile(c->campaign, c->record_path(c->user_data));
}
