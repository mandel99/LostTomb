#include "monuments/GoalScoreLive.h"
#include "scenario/DefinitionCounts.h"
#include "core/PercentageAdjust.h"
/* Verified from PE jump tables 004F7D40/004F7D68 and 004F7E00/004F7E28.
   Zero = not used, otherwise signed division by 16 or 32. */
static const uint8_t resourceDivisor[30]={32,0,0,0,0,0,0,32,0,16,0,0,16,0,16,0,16,32,16,32,0,0,16,32,32,32,0,16,0,32};
/* Native building-type dispatch 004F7DC0 (type - 183), default 13. */
static const uint8_t progressCase[54]={0,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,1,1,13,2,13,13,3,13,13,13,13,13,13,13,13,4,13,13,5,13,6,7,8,9,13,13,13,10,11,12};
_Static_assert(offsetof(BuildingTypeRecord,buildingType)==0x10 && offsetof(BuildingTypeRecord,prevPartBuildingId)==0x38 && sizeof(BuildingTypeRecord)==264,"native building layout");
_Static_assert(offsetof(PyramidProgressReport,percent)==0x34,"pyramid progress report offset");
long double MonumentGoalScoreLive(const MonumentGoalScoreLiveState *c,
    uint8_t maximumScore)
{
    long double sum=0;
    uint8_t incomplete=0;
    if(ScenarioGoalTextCount(c->goalTextIds)!=0) {
        if(maximumScore) {
            for(int i=0;i<3;i++) {
                int32_t id=c->goalTextIds[i];
                if(id) sum+=c->definitions[id].weight;
            }
        } else {
            /* Native spills the accumulated integral score to m64 after each goal. */
            double accumulated=0;
            for(int i=0;i<3;i++) {
                const CityRecord *s=&c->players[*c->currentPlayer];
                int32_t building=s->monumentBuildingIds[i];
                if(!building) continue;
                const GoalDefinitionLive *goal=&c->definitions[s->monumentDefinitionIds[i]];
                const BuildingTypeRecord *record=&c->buildings[building];
                uint32_t type=(uint32_t)((int32_t)record->buildingType-183);
                if(type>=FortGround) continue;
                int32_t percent;
                switch(progressCase[type]) {
                case 0: {
                    PyramidProgressReport report;
                    if(record->prevPartBuildingId!=0) continue;
                    PyramidBuildProgressReport(c->pyramid,building,&report);
                    if(!(uint8_t)PyramidReadyForCompletion(c->pyramidCompletion,building)) incomplete=1;
                    percent=report.percent;break;
                }
                case 1: percent=((const uint8_t *)record)[0x55]; /* 799A2D - 7999D8 */
                    if(percent<100) incomplete=1;break;
                case 2: {
                    int32_t stage=c->players[*c->currentPlayer].sphinxStage;
                    if(stage<16) incomplete=1;
                    percent=(stage*100)/16;break;
                }
                case 3: percent=SunTempleProgress(c->complex,building,(int32_t *)0);goto percentageChecked;
                case 4: percent=MausoleumProgress(c->complex,building,(int32_t *)0);goto percentageChecked;
                case 5: percent=LibraryProgress(c->library,building,(int32_t *)0);goto percentageChecked;
                case 6: percent=CaesareumProgress(c->caesareum,building,(int32_t *)0);goto percentageChecked;
                case 7: percent=LighthouseProgress(c->lighthouse,building,(int32_t *)0);goto percentageChecked;
                case 8: percent=SmallRoyalTombProgress(c->smallTomb,building,(int32_t *)0);goto percentageChecked;
                case 9: percent=AbuSimbelProgress(c->buildings,building,(int32_t *)0);goto percentageChecked;
                case 10: percent=MediumRoyalTombProgress(c->mediumTomb,building,(int32_t *)0);goto percentageChecked;
                case 11: percent=LargeRoyalTombProgress(c->largeTomb,building,(int32_t *)0);goto percentageChecked;
                case 12: percent=GrandRoyalTombProgress(c->grandTomb,building,(int32_t *)0);goto percentageChecked;
                default: continue;
                percentageChecked: if(percent<100) incomplete=1;break;
                }
                accumulated+=(double)AdjustByPercentage(goal->weight,percent);
            }
            sum=(long double)accumulated;
        }
        /* Resource ids start at 1: divisor i pairs with resource i + 1
           (004F790E/004F7C94 step ESI past slot 0 before the first case). */
        for(int i=0;i<30;i++) {
            uint8_t divisor=resourceDivisor[i];
            if(divisor && c->resourceGoals[i+1])
                sum+=(maximumScore?c->resourceGoals[i+1]:c->resourceDelivered[i+1])/divisor;
        }
    }
    /* Literal binary64 constants 00570128, 0056F690, 0056F520, 0056F5A0. */
    sum=c->sqrtExtended(sum)*(long double)6.32+(long double)0.5;
    if(incomplete) {
        sum-=(long double)1.0;
        if(sum<0) sum=0;
    }
    return sum;
}
