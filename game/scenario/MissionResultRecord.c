/* Mission completion record in the player profile. */
#include "scenario/MissionResultRecord.h"

#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(MissionResultRecordContext) == 0x4c &&
    offsetof(MissionResultRecordContext, culture) == 0x28 &&
    offsetof(MissionResultRecordContext, completed) == 0x48, "native mission result record");


void MissionResultRecord(const MissionResultContext *c, int32_t mission,
    int32_t rank, int32_t scoreValue, int32_t months)
{
    const ScenarioPlayerRuntime *p =
        (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
    MissionResultRecordContext *r = &c->records[mission];

    r->culture = p->cultureRating;
    r->monuments = (int32_t)p->difficulty; /* native stores the difficulty here */
    r->treasury = p->treasury;
    r->population = p->population;
    r->kingdom = p->kingdomRating;
    r->mission = mission;
    r->completed = 1;
    r->rank = rank;
    /* Native unbounded strcpy of the player name. */
    memcpy(r->playerName, c->playerName, strlen(c->playerName) + 1);
    r->prosperity = p->prosperityRating;
    r->scoreValue = scoreValue;
    r->months = months;
    (void)c->saveProfile(c->campaign, c->recordPath(c->userData));
}
