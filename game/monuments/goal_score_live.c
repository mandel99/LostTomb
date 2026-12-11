#include "pharaoh/monuments/goal_score_live.h"
#include "pharaoh/scenario/definition_counts.h"
#include "pharaoh/core/percentage_adjust.h"
/* Verified from PE jump tables 004F7D40/004F7D68 and 004F7E00/004F7E28.
   Zero = not used, otherwise signed division by 16 or 32. */
static const uint8_t resource_divisor[30]={32,0,0,0,0,0,0,32,0,16,0,0,16,0,16,0,16,32,16,32,0,0,16,32,32,32,0,16,0,32};
/* Native building-type dispatch 004F7DC0 (type - 183), default 13. */
static const uint8_t progress_case[54]={0,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,1,1,13,2,13,13,3,13,13,13,13,13,13,13,13,4,13,13,5,13,6,7,8,9,13,13,13,10,11,12};
_Static_assert(offsetof(PharaohBuildingTypeRecord,building_type)==0x10 && offsetof(PharaohBuildingTypeRecord,runtime_value_038)==0x38 && sizeof(PharaohBuildingTypeRecord)==264,"native building layout");
_Static_assert(offsetof(PharaohPyramidProgressReport,percent)==0x34,"pyramid progress report offset");
long double pharaoh_monument_goal_score_live(const PharaohMonumentGoalScoreLive *c,
    uint8_t maximum_score)
{
    long double sum=0;
    uint8_t incomplete=0;
    if(pharaoh_scenario_goal_text_count(c->goal_text_ids)!=0) {
        if(maximum_score) {
            for(int i=0;i<3;i++) {
                int32_t id=c->goal_text_ids[i];
                if(id) sum+=c->definitions[id].weight;
            }
        } else {
            /* Native spills the accumulated integral score to m64 after each goal. */
            double accumulated=0;
            for(int i=0;i<3;i++) {
                const PharaohPlayerGoalSlotsLive *s=&c->slots[*c->current_player];
                int32_t building=s->buildings[i];
                if(!building) continue;
                const PharaohGoalDefinitionLive *goal=&c->definitions[s->definitions[i]];
                const PharaohBuildingTypeRecord *record=&c->buildings[building];
                uint32_t type=(uint32_t)((int32_t)record->building_type-183);
                if(type>=54) continue;
                int32_t percent;
                switch(progress_case[type]) {
                case 0: {
                    PharaohPyramidProgressReport report;
                    if(record->runtime_value_038!=0) continue;
                    pharaoh_pyramid_build_progress_report(c->pyramid,building,&report);
                    if(!(uint8_t)pharaoh_pyramid_ready_for_completion(c->pyramid_completion,building)) incomplete=1;
                    percent=report.percent;break;
                }
                case 1: percent=((const uint8_t *)record)[0x55]; /* 799A2D - 7999D8 */
                    if(percent<100) incomplete=1;break;
                case 2: {
                    int32_t population=c->population[*c->current_player].value;
                    if(population<16) incomplete=1;
                    percent=(population*100)/16;break;
                }
                case 3: percent=pharaoh_sun_temple_progress(c->complex,building,(int32_t *)0);goto percentage_checked;
                case 4: percent=pharaoh_mausoleum_progress(c->complex,building,(int32_t *)0);goto percentage_checked;
                case 5: percent=pharaoh_library_progress(c->library,building,(int32_t *)0);goto percentage_checked;
                case 6: percent=pharaoh_caesareum_progress(c->caesareum,building,(int32_t *)0);goto percentage_checked;
                case 7: percent=pharaoh_lighthouse_progress(c->lighthouse,building,(int32_t *)0);goto percentage_checked;
                case 8: percent=pharaoh_small_royal_tomb_progress(c->small_tomb,building,(int32_t *)0);goto percentage_checked;
                case 9: percent=pharaoh_abu_simbel_progress(c->buildings,building,(int32_t *)0);goto percentage_checked;
                case 10: percent=pharaoh_medium_royal_tomb_progress(c->medium_tomb,building,(int32_t *)0);goto percentage_checked;
                case 11: percent=pharaoh_large_royal_tomb_progress(c->large_tomb,building,(int32_t *)0);goto percentage_checked;
                case 12: percent=pharaoh_grand_royal_tomb_progress(c->grand_tomb,building,(int32_t *)0);goto percentage_checked;
                default: continue;
                percentage_checked: if(percent<100) incomplete=1;break;
                }
                accumulated+=(double)pharaoh_adjust_by_percentage(goal->weight,percent);
            }
            sum=(long double)accumulated;
        }
        /* Resource ids start at 1: divisor i pairs with resource i + 1
           (004F790E/004F7C94 step ESI past slot 0 before the first case). */
        for(int i=0;i<30;i++) {
            uint8_t divisor=resource_divisor[i];
            if(divisor && c->resource_goals[i+1])
                sum+=(maximum_score?c->resource_goals[i+1]:c->resource_delivered[i+1])/divisor;
        }
    }
    /* Literal binary64 constants 00570128, 0056F690, 0056F520, 0056F5A0. */
    sum=c->sqrt_extended(sum)*(long double)6.32+(long double)0.5;
    if(incomplete) {
        sum-=(long double)1.0;
        if(sum<0) sum=0;
    }
    return sum;
}
