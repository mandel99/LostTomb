#include "ui/BriefingHint.h"
#include <stddef.h>

_Static_assert(sizeof(ScenarioPlayerRuntime)==0x49d8 &&
    offsetof(ScenarioPlayerRuntime,monumentRating)==0x42d4,
    "native tutorial monument rating");

/* Complete typed reuse of TutorialManager/HintText.c. Native priorities,
 * signed building counts, and the unchanged text slot on failure are retained. */
uint8_t BriefingSelectTutorialHint(const BriefingHintContext *c)
{
    const uint8_t *const flags=c->tutorialFlags;
    int32_t hint;
    if(*c->scenarioMode!=0) return 0;
    switch(*c->missionId) {
    case 0:
        if(flags[0] && c->activeBuildings[167]<1) hint=17;
        else if(flags[3] && c->activeBuildings[81]<1) hint=18;
        else if(flags[2]) hint=20;
        else if(flags[1]) hint=19;
        else hint=21;
        break;
    case 1:
        if(flags[5]) hint=22;
        else if(flags[4]) hint=23;
        else hint=24;
        break;
    case 2:
        if(flags[6] && c->activeBuildings[206]<1 &&
            c->activeBuildings[46]<1) hint=25;
        else if(flags[9]) hint=26;
        else if(flags[7]) hint=27;
        else hint=28;
        break;
    case 3:
        if(flags[10]) return 0;
        hint=33;
        break;
    case 4:
        if(c->players[*c->currentPlayer].monumentRating==*c->monumentGoal)
            return 0;
        if(flags[13]) hint=32;
        else if(flags[12]) hint=29;
        else if(flags[11]) hint=30;
        else hint=31;
        break;
    default:return 0;
    }
    TextSelect(c->selection,62,hint);
    return 1;
}
