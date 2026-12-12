#include "pharaoh/military/formation_morale_live.h"
#include "pharaoh/military/formation_ids.h"
_Static_assert(sizeof(PharaohNativeLegionRecord)==0x90,"formation stride");
_Static_assert(offsetof(PharaohNativeLegionRecord,kind)==0x42,"kind offset");
_Static_assert(offsetof(PharaohNativeLegionRecord,previous_movement_mode)==0x62,"mode offset");
_Static_assert(offsetof(PharaohNativeLegionRecord,herd_kind)==0x69,"herd offset");
_Static_assert(offsetof(PharaohNativeLegionRecord,months_from_home)==0x72,"home offset");
_Static_assert(offsetof(PharaohNativeLegionRecord,months_very_low_morale)==0x73,"low morale offset");
_Static_assert(offsetof(PharaohNativeLegionRecord,months_low_morale)==0x66,"morale offset");
_Static_assert(offsetof(PharaohNativeLegionRecord,recent_fight)==0x50,"fight offset");
_Static_assert(offsetof(PharaohNativeLegionRecord,movement_mode)==0x2a,"movement offset");
/* 0x004B7960 */
void pharaoh_formation_update_morale_live(PharaohNativeLegionRecord *formations)
{
    for (int32_t id=1;id<=49;++id) {
        PharaohNativeLegionRecord *f=&formations[id];
        if (f->state!=FormationStateInUse || f->herd_kind!=0) continue;
        if (f->kind==0) pharaoh_formation_change_morale_native(formations,id,0);
        else if (f->deployment_blocked==0) {
            if (f->recent_fight==0) {
                uint8_t count=(uint8_t)(f->months_from_home+1u); f->months_from_home=count;
                if (count>3) {
                    if (count>100) f->months_from_home=100;
                    pharaoh_formation_change_morale_native(formations,id,-5);
                }
            }
        } else {
            f->months_from_home=0; f->months_very_low_morale=0; f->months_low_morale=0;
            pharaoh_formation_change_morale_native(formations,id,5);
            if (f->movement_mode==FormationLayoutMopUp) f->movement_mode=f->previous_movement_mode;
        }
    }
}
