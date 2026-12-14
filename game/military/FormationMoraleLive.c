#include "military/FormationMoraleLive.h"
#include "military/FormationIds.h"
#include "military/FormationRecord.h"
/* 0x004B7960 */
void FormationUpdateMoraleLive(FormationRecord *formations)
{
    for (int32_t id=1;id<=49;++id) {
        FormationRecord *f=&formations[id];
        if (f->state!=FormationStateInUse || f->herdKind!=0) continue;
        if (f->isLegion==0) FormationChangeMoraleNative(formations,id,0);
        else if (f->isAtFort==0) {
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
            if (f->layout==FormationLayoutMopUp) f->layout=f->previousLayout;
        }
    }
}
