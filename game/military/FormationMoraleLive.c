#include "military/FormationMoraleLive.h"
#include "military/FormationIds.h"
_Static_assert(sizeof(NativeLegionRecord)==0x90,"formation stride");
_Static_assert(offsetof(NativeLegionRecord,kind)==0x42,"kind offset");
_Static_assert(offsetof(NativeLegionRecord,previousMovementMode)==0x62,"mode offset");
_Static_assert(offsetof(NativeLegionRecord,herdKind)==0x69,"herd offset");
_Static_assert(offsetof(NativeLegionRecord,monthsFromHome)==0x72,"home offset");
_Static_assert(offsetof(NativeLegionRecord,monthsVeryLowMorale)==0x73,"low morale offset");
_Static_assert(offsetof(NativeLegionRecord,monthsLowMorale)==0x66,"morale offset");
_Static_assert(offsetof(NativeLegionRecord,recentFight)==0x50,"fight offset");
_Static_assert(offsetof(NativeLegionRecord,movementMode)==0x2a,"movement offset");
/* 0x004B7960 */
void FormationUpdateMoraleLive(NativeLegionRecord *formations)
{
    for (int32_t id=1;id<=49;++id) {
        NativeLegionRecord *f=&formations[id];
        if (f->state!=FormationStateInUse || f->herdKind!=0) continue;
        if (f->kind==0) FormationChangeMoraleNative(formations,id,0);
        else if (f->deploymentBlocked==0) {
            if (f->recentFight==0) {
                uint8_t count=(uint8_t)(f->monthsFromHome+1u); f->monthsFromHome=count;
                if (count>3) {
                    if (count>100) f->monthsFromHome=100;
                    FormationChangeMoraleNative(formations,id,-5);
                }
            }
        } else {
            f->monthsFromHome=0; f->monthsVeryLowMorale=0; f->monthsLowMorale=0;
            FormationChangeMoraleNative(formations,id,5);
            if (f->movementMode==FormationLayoutMopUp) f->movementMode=f->previousMovementMode;
        }
    }
}
