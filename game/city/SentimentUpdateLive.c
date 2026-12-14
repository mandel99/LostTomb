#include "city/SentimentUpdateLive.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "city/MoodCauseIds.h"
_Static_assert(sizeof(BuildingTypeRecord)==264 && offsetof(BuildingTypeRecord,subtype)==0x12,"building layout");
_Static_assert(offsetof(HouseModel,foodTypes)==0x28 && offsetof(HouseModel,crimeGrowth)==0x3c,"house model fields");
static ScenarioPlayerRuntime *Player(const SentimentUpdateLive*c){return (ScenarioPlayerRuntime*)(void*)c->players+*c->currentPlayer;}
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
void CitySentimentUpdateLive(const SentimentUpdateLive*c){
    int32_t wage=c->wageBonus(c->user),pop=c->housePopulation(c->user,*c->currentPlayer);ScenarioPlayerRuntime*p=Player(c);
    if(pop<p->population){c->removeCensus(c->user,*c->currentPlayer,Sub(p->population,pop));p=Player(c);}
    int32_t tax=(int32_t)p->taxCoverage[2];tax=tax?Add(tax,10)/10:0;if(tax>10)tax=10;
    int32_t taxEffect=c->taxMood[Add((int32_t)((uint32_t)p->taxRate*11u),tax)];
    int32_t v=Sub(Sub((int32_t)p->wageRate,p->wageRateKingdom),wage),wageEffect=v<0?(v/2?v/2:-1):v>=8?4:v>=5?3:v>=2?2:v>0?1:0;
    p->sentimentWageRate=(int32_t)p->wageRate;v=p->unemploymentRate;int32_t laborEffect=v>=26?-3:v>=18?-2:v>=11?-1:v<5;p->sentimentUnemployment=v;
    int32_t housing=0;if(p->sentimentHousingDue){housing=c->housingMood(c->user);p=Player(c);p->sentimentHousingDue=0;}else p->sentimentHousingDue=1;
    int32_t foodCount=0,houseCount=0,foodSum=0,housingSum=0,foodEffect=0,housingEffect=0;
    int32_t difficulty=*c->difficulty;
    for(int id=1;id<4000;id++){
        BuildingTypeRecord*b=c->buildings+id;
        if(b->state!=BuildingStateInUse||!b->houseSize)continue;
        if(!b->housePopulation){b->houseSentiment=(int8_t)(uint8_t)(c->baseMood[difficulty]+10u);continue;}
        if(p->population<300){foodEffect=laborEffect=taxEffect=wageEffect=housingEffect=0;b->houseSentiment=(int8_t)(uint8_t)(c->baseMood[difficulty]+(p->population<200?10u:0u));b->houseCrimeRisk=0;continue;}
        const HouseModel*m=c->models+b->subtype;
        b->houseCrimeRisk=Add(b->houseCrimeRisk,m->crimeGrowth);b->houseSentiment=(int8_t)(uint8_t)((uint8_t)b->houseSentiment+(uint32_t)laborEffect+(uint32_t)wageEffect+(uint32_t)taxEffect);++houseCount;
        foodEffect=housingEffect=0;
        if(m->foodTypes==0){housingSum=Add(housingSum,housing);b->houseHungerMonths=0;housingEffect=housing;}
        else{++foodCount;if(b->houseFoodVariety>=2){foodEffect=2;b->houseHungerMonths=0;}else if(b->houseFoodVariety==1){foodEffect=1;b->houseHungerMonths=0;}else{++b->houseHungerMonths;if(b->houseHungerMonths>3)b->houseHungerMonths=3;foodEffect=b->houseHungerMonths>=3?-3:b->houseHungerMonths>=2?-2:-1;}foodSum=Add(foodSum,foodEffect);}
        b->houseSentiment=(int8_t)(uint8_t)((uint8_t)b->houseSentiment+(uint32_t)housingEffect+(uint32_t)foodEffect);
        if(b->houseSentiment<0)b->houseSentiment=0;if(b->houseSentiment>100)b->houseSentiment=100;difficulty=*c->difficulty;
    }
    if(foodCount)foodEffect=foodSum/foodCount;if(houseCount)housingEffect=housingSum/houseCount;
    int32_t count=0,sum=0;for(int id=1;id<4000;id++){const BuildingTypeRecord*b=c->buildings+id;if(b->state==BuildingStateInUse&&b->houseSize&&b->housePopulation){++count;sum=Add(sum,b->houseSentiment);}}
    if(!count)p->happiness=60;else{p->happiness=sum/count;if(p->templeComplexEnabled&&BuildingGroupIndex(c->buildings,p->templeComplexBuildingId)==4){p=Player(c);if(TempleUpgradePresent(c->buildings,p->templeComplexBuildingId,2)){p=Player(c);v=Add(p->happiness,10);p->happiness=v>=100?100:v;}}}
    p=Player(c);int32_t worst=0;int32_t effects[]={foodEffect,laborEffect,taxEffect,wageEffect,housingEffect};
    for(int i=0;i<5;i++)if(effects[i]<worst){worst=effects[i];p->sentimentLowMoodCause=i+1;}
    if((*c->warningMode>=2||*c->scenarioMode)&&p->previousHappiness/10!=p->happiness/10&&p->population>300){
        int32_t mood=p->happiness,reason=p->sentimentLowMoodCause,message=mood<=0?0x69:mood>=100?0x74:mood/10+0x6a,detail=(mood<50&&reason!=LowMoodCauseNone)?Add(reason,0x74):0;
        if(message)c->postWarning(c->user,message,0,0);if(detail)c->postWarning(c->user,detail,0,0);
    }
    p=Player(c);p->previousHappiness=p->happiness;
}
