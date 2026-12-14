#include "religion/GodMoodLive.h"
#include "religion/BuildingTypes.h"
#include "scenario/PlayerRecord.h"
#include "religion/GodIds.h"
static ScenarioPlayerRuntime *Player(const GodMoodLive*c){return (ScenarioPlayerRuntime *)(void *)c->players+*c->currentPlayer;}
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
/* Low bytes of 5 DWORDs at each original table address in .rdata. */
static const uint8_t happy[4][5]={{6,4,2,1,1},{3,2,1,1,0},{2,1,0,0,0},{0,0,0,0,0}}; /* 56F720,734,748,75C */
static const uint8_t wrath[4][5]={{0,0,0,0,0},{0,0,0,1,2},{0,1,1,2,3},{1,1,2,4,5}}; /* 56F784,798,7AC,7C0 */
void CityGodsUpdateMoodLive(const GodMoodLive*c,int32_t advance){
    ScenarioPlayerRuntime*p=Player(c);
    if(!*c->scenarioMode&&!c->tutorialFlags[0]){for(int i=0;i<5;i++){p->godMoods[i]=30;p->godDisplayedMoods[i]=30;}return;}
    for(int i=0;i<5;i++)if(c->godStatus[i])p->godMoods[i]=(int8_t)c->godCoverage[i];
    for(int i=0;i<5;i++)if(c->godStatus[i]){int32_t v=p->godMonthsSinceFestival[i];if(v>40)v=40;p->godMoods[i]=(int8_t)(p->godMoods[i]+12u-(uint32_t)v);}
    int32_t pop=p->population,minimum=pop<400?50:pop<450?40:pop<500?30:pop<550?20:pop<600?10:0,maximum=100-minimum;
    for(int i=0;i<5;i++)if(c->godStatus[i]){int8_t*t=&p->godMoods[i];if((int8_t)*t>100)*t=100;if((int8_t)*t<minimum)*t=(int8_t)minimum;if((int8_t)*t>maximum)*t=(int8_t)maximum;}
    if(!advance)return;
    uint8_t mode=*c->warningMode;int32_t scenario=*c->scenarioMode;
    for(int i=0;i<5;i++)if(c->godStatus[i]){int8_t*m=&p->godDisplayedMoods[i];int8_t target=(int8_t)p->godMoods[i];if((int8_t)*m>target)--*m;else if((int8_t)*m<target)++*m;
        if(!*c->warningText&&!scenario&&!mode&&(int8_t)*m<50)*m=50;}
    int32_t god=(int32_t)CrtRandomNext(c->random)%5;p=Player(c);
    if(god<=4&&c->godStatus[god]){int8_t m=(int8_t)p->godDisplayedMoods[god];int8_t*w=&p->godWrathBolts[god],*h=&p->godHappyAnkhs[god];
        if(m>50){int k=m>=90?0:m>=80?1:m>=70?2:3;*h=(int8_t)(*h+happy[k][*c->difficulty]);*w=0;}
        else if(m==50)*w=0;
        else{int k=m>30?0:m>20?1:m>10?2:3;*h=0;*w=(int8_t)(*w+wrath[k][*c->difficulty]);}
        if((int8_t)*w>=50)*w=50;if((int8_t)*h>=50)*h=50;
    }
    for(int i=0;i<5;i++){if((int8_t)p->godDisplayedMoods[i]<50)p->godHappyAnkhs[i]=0;if((int8_t)p->godDisplayedMoods[i]>50)p->godWrathBolts[i]=0;}
    if(!*c->scenarioMode&&*c->warningText==*c->tutorialText&&!c->tutorialFlags[1]&&c->tutorialFlags[0]&&(int8_t)p->godDisplayedMoods[4]>=40)c->tutorialComplete(c->user,5);
    if(*c->day!=0)return;
    c->decreaseEffectTimers(c->user);p=Player(c);
    if(p->templeComplexEnabled==0){for(int i=0;i<5;i++)if(c->godStatus[i]==GodStatusPatron)p->godMoods[i]=(int8_t)(((int8_t)p->godMoods[i]*98+50)/100);}
    else for(int i=0;i<5;i++)if(c->godStatus[i]){
        p=Player(c);int32_t type=ReligionBuildingTypeForGod(i,GodBuildingTempleComplex);
        int32_t factor=c->buildings[p->templeComplexBuildingId].buildingType==type?115:c->godStatus[i]==2?90:c->godStatus[i]==1?95:0;
        if(factor)p->godMoods[i]=(int8_t)(((int8_t)p->godMoods[i]*factor+50)/100);
    }
    for(int i=0;i<5;i++)if(c->godStatus[i]){int8_t*t=&Player(c)->godMoods[i];if((int8_t)*t>100)*t=100;if((int8_t)*t<minimum)*t=(int8_t)minimum;}
    p=Player(c);for(int i=0;i<5;i++)if(c->godStatus[i]){int32_t*t=&p->godMonthsSinceFestival[i];*t=Add(*t,1);}
    /* Native CRT rand returns 0..32767, so god>4 is unreachable with that owner. */
    if(god>4&&c->selectAngriest(c->user))god=Add(Player(c)->angriestGod,-1);
    if(!*c->effectsEnabled)return;
    int32_t r=(int32_t)CrtRandomNext(c->random)%3;c->applyEffect(c->user,god,r,-1);
    p=Player(c);int32_t low=100;for(int i=0;i<5;i++)if(c->godStatus[i]&&(int8_t)p->godDisplayedMoods[i]<low)low=(int8_t)p->godDisplayedMoods[i];
    int32_t delay=p->godLowMoodDelay;if(delay)p->godLowMoodDelay=Add(delay,-1);else if(low<30)p->godLowMoodDelay=20;
}
