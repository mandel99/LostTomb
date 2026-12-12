#include "pharaoh/monuments/completion_live.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/ui/message_ids.h"
#include "pharaoh/building/building_state_ids.h"
/* 0x0046F200 */
void pharaoh_monument_check_completion_live(const PharaohMonumentCompletionContext *c)
{
    static const int16_t pyramid_phrases[5]={0x22b,0x22d,0x229,0x227,0x22f}; /* 0x0046F79C */
    int16_t phrases[15];
    phrases[0]=phrases[1]=phrases[2]=-1;
    for(int32_t id=1;id<4000;++id){
        PharaohBuildingTypeRecord *b=&c->buildings[id];
        if(b->state!=BuildingStateInUse)continue;
        int32_t progress,skip=0;
        uint8_t *flag=NULL;
        int16_t phrase=-1;
        int tomb=-1;
        switch(b->building_type){
        case BuildingPyramid:
            if(pharaoh_pyramid_is_complete(c->buildings,id,c->pyramid) && b->pyramid_completion_shown==0){
                const uint32_t style=(uint32_t)*c->pyramid_style-1u;
                if(style<5){phrases[0]=pyramid_phrases[style];phrases[1]=(int16_t)(phrases[0]-1);}
                b->pyramid_completion_shown=1;goto post;
            }
            id+=(*c->pyramid_style==5?c->mastaba_parts:c->pyramid_parts)[b->pyramid_size_variant]-1;
            continue;
        case BuildingSmallObelisk:case BuildingLargeObelisk:
            if(b->pyramid_work_phase==100 && b->pyramid_completion_shown==0){b->pyramid_completion_shown=1;phrase=0x233;goto set_phrases;}
            continue;
        case BuildingSphinx:{
            PharaohMonumentCompletionPlayer *p=&c->players[*c->current_player];
            if(p->sphinx_stage>=16 && p->sphinx_completion_shown==0){p->sphinx_completion_shown=1;phrase=0x231;goto set_phrases;}
            continue;
        }
        case BuildingSunTemple:progress=pharaoh_sun_temple_progress(c->complex,id,0);flag=&b->complex_completion_shown;skip=99;phrase=0x235;break;
        case BuildingMausoleum:progress=pharaoh_mausoleum_progress(c->complex,id,0);flag=&b->mausoleum_completion_shown;skip=115;phrase=0x23f;break;
        case BuildingAlexandriaLibrary:progress=pharaoh_library_progress(c->library,id,0);flag=&b->complex_completion_shown;skip=24;phrase=0x237;break;
        case BuildingCaesareum:progress=pharaoh_caesareum_progress(c->caesareum,id,0);flag=&b->complex_completion_shown;skip=8;phrase=0x23b;break;
        case BuildingLighthouse:progress=pharaoh_lighthouse_progress(c->lighthouse,id,0);flag=&b->complex_completion_shown;skip=1;phrase=0x23d;break;
        case BuildingAbuSimbel:progress=pharaoh_abu_simbel_progress(c->buildings,id,0);flag=&b->abu_simbel_completion_shown;skip=15;phrase=0x239;break;
        case BuildingSmallRoyalTomb:progress=pharaoh_small_royal_tomb_progress(c->tombs[0],id,0);flag=&b->royal_tomb_completion_shown;skip=166;phrase=0x241;tomb=0;break;
        case BuildingMediumRoyalTomb:progress=pharaoh_medium_royal_tomb_progress(c->tombs[1],id,0);flag=&b->royal_tomb_completion_shown;skip=157;phrase=0x243;tomb=1;break;
        case BuildingLargeRoyalTomb:progress=pharaoh_large_royal_tomb_progress(c->tombs[2],id,0);flag=&b->royal_tomb_completion_shown;skip=436;phrase=0x245;tomb=2;break;
        case BuildingGrandRoyalTomb:progress=pharaoh_grand_royal_tomb_progress(c->tombs[3],id,0);flag=&b->royal_tomb_completion_shown;skip=512;phrase=0x247;tomb=3;break;
        default:continue;
        }
        if(progress>=100 && (tomb!=0 || b->runtime_value_016>=-1) && *flag==0){
            if(tomb>=0){pharaoh_city_refresh_tomb_overlay(c->overlay);pharaoh_map_refresh_all_tiles(c->surface);}
            *flag=1;
            goto set_phrases;
        }
        id+=skip;
        continue;
set_phrases:
        phrases[0]=phrase;phrases[1]=(int16_t)(phrase-1);
post:
        *c->event54_popup=1;
        pharaoh_city_message_post(c->message,MessageMonumentComplete,UINT32_MAX,0,phrases,0);
        return;
    }
}
