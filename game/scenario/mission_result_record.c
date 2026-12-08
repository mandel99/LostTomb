/* Mission completion record in the player profile. */
#include "pharaoh/scenario/mission_result_record.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(PharaohMissionResultRecord) == 0x4c &&
    offsetof(PharaohMissionResultRecord, culture) == 0x28 &&
    offsetof(PharaohMissionResultRecord, completed) == 0x48, "native mission result record");

static int32_t field(const uint8_t *p, size_t offset)
{
    int32_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

void pharaoh_mission_result_record(const PharaohMissionResultContext *c, int32_t mission,
    int32_t rank, int32_t score_value, int32_t months)
{
    const uint8_t *p = c->players + (size_t)*c->current_player * 0x49d8u;
    PharaohMissionResultRecord *r = &c->records[mission];

    r->culture = field(p, 0x42cc);
    r->monuments = field(p, 0x47a8);
    r->treasury = field(p, 0x0c);
    r->population = field(p, 0x24);
    r->kingdom = field(p, 0x42d8);
    r->mission = mission;
    r->completed = 1;
    r->rank = rank;
    /* Native unbounded strcpy of the player name. */
    memcpy(r->player_name, c->player_name, strlen(c->player_name) + 1);
    r->prosperity = field(p, 0x42d0);
    r->score_value = score_value;
    r->months = months;
    (void)c->save_profile(c->campaign, c->record_path(c->user_data));
}
