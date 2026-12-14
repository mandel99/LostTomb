#include "ui/AdvisorHintLive.h"
#include "city/MoodCauseIds.h"
#include "scenario/PlayerRecord.h"
#include "events/EventQueries.h"
#include "ui/AdvisorIds.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Scale100(int32_t a){return (int32_t)((uint32_t)a*100u);}
static ScenarioPlayerRuntime *Player(const AdvisorHintLive*c){return (ScenarioPlayerRuntime *)(void *)c->players+*c->currentPlayer;}
static int32_t X(const AdvisorHintLive*c,int32_t delta){return Add(*c->g.panelX,delta);}
static int32_t Y(const AdvisorHintLive*c,int32_t delta){return Add(*c->g.panelY,delta);}
void AdvisorHintDrawLive(const AdvisorHintLive*c){
    int32_t entry=-1,button=AdvisorNone;ScenarioPlayerRuntime*p=Player(c);
    switch(*c->buttonParameter){
    case 0:{int32_t v=p->sentimentLowMoodCause;switch(v){case LowMoodCauseFood:case LowMoodCauseSlums:button=AdvisorPopulation;break;case LowMoodCauseJobs:case LowMoodCauseWages:button=AdvisorLabor;break;case LowMoodCauseTaxes:button=AdvisorFinance;break;default:break;}
        if(p->happiness<50)entry=Add(v,0x25);else if(p->happiness<100){entry=0x2a;button=AdvisorNone;}break;}
    case 1:{entry=p->noImmigrationCause;if(entry==0||entry==1)button=AdvisorLabor;else if(entry==2||entry==3)button=AdvisorPopulation;
        int32_t mode=p->migrationState;if(mode==1){
            if(Add(p->kingdomSoldiersPresent,p->enemyPresenceTicks)>3)entry=-1;
            else if(p->migrationNewcomers>=5){entry=0x44;button=AdvisorNone;}
            else if(p->refusedImmigrantsToday!=0||p->roomInHouses<=0){entry=0x3c;button=AdvisorPopulation;}
            else if(p->migrationPercentage>=80){entry=0x44;button=AdvisorNone;}
            else entry=Add(entry,0x3d);
        }else if(mode==0){if(p->refusedImmigrantsToday==0&&p->roomInHouses>0)entry=Add(entry,0x46);else{entry=0x45;button=AdvisorPopulation;}}
        else{entry=0x43;button=AdvisorNone;}break;}
    case 2:{int32_t a=p->unemploymentRate,b=p->laborUnfilled;button=AdvisorLabor;
        if(a>=18)entry=0x55;else if(a>=11)entry=0x56;else if(a>=6)entry=0x57;else if(a>0)entry=0x58;
        else if(b>=21)entry=0x59;else if(b>=11)entry=0x5a;else if(b>=6)entry=0x5b;else if(b>0)entry=0x5c;
        if(a<6&&b<6)entry=0x5d;break;}
    case 3:button=AdvisorPopulation;if((int32_t)p->foodMonths<=0)entry=99;else if(Scale100((int32_t)p->foodStoredTotal)/p->foodMonthlyNeed<50)entry=100;else entry=102;break;
    case 4:{button=AdvisorPopulation;entry=0xd4;if(p->population!=0){int32_t v=c->foodSupply(c->user);p=Player(c);v=Scale100(v)/p->population;
        entry=v>150?0xd9:v>110?0xd8:v>95?0xd7:v>85?0xd6:v>70?0xd5:0xd4;}break;}
    case 5:button=AdvisorHealth;entry=Add(p->healthRating/10,0x72);break;
    case 6:{button=AdvisorReligion;int low=0,high=0,minimum=100;
        for(int i=0;i<5;i++){int v=p->godMoods[i];if(v<40)++low;if(v<minimum)minimum=v;}
        for(int i=0;i<5;i++)if(p->godMoods[i]>60)++high;
        if(low==0){if(high<=2)entry=0x92+high;}else entry=(low>=4?0x8a:0x92-2*low)+(minimum<20);break;}
    case 7:{button=AdvisorFinance;int32_t n=Add((int32_t)p->taxesUncollected[1],(int32_t)p->taxesUncollected[0]);if(n&&Add((int32_t)p->taxesCollected[1],(int32_t)p->taxesCollected[0])/n<1)entry=0x9b;
        else entry=p->treasury>p->treasuryCopy?0x9c:0x9d+(p->treasury<p->treasuryCopy);break;}
    case 8:{button=AdvisorFinance;int32_t v=p->crimeLevel;entry=v>=10?0xa5:v==0?0xa9:v<2?0xa8:0xa6+(v<5);break;}
    case 9:{int enabled=0,status5=0,status67=0;for(const uint8_t*r=c->nextRequest(c->user,0);r;r=c->nextRequest(c->user,r)){
        const ScenarioEvent*e=(const ScenarioEvent*)(const void*)r;if((uint16_t)e->itemRuntimeValue!=Troops)continue;if(c->requestEnabled(c->user,r))enabled=1;uint16_t s=(uint16_t)e->state;if(s==5)status5=1;if(s==6||s==7)status67=1;}
        p=Player(c);button=AdvisorMilitary;if(p->kingdomSoldiersPresent!=0)entry=0xb5;else if(p->enemyPresenceTicks!=0)entry=0xb4;
        else if(c->invasionRunning(c->user))entry=0xb3;else if(status67||status5)entry=0xb7;else if(enabled)entry=0xb6;else{p=Player(c);entry=0xb1+(p->soldiers>=0);}break;}
    case 10:{int count=0;for(const uint8_t*r=c->nextRequest(c->user,0);r;r=c->nextRequest(c->user,r)){
        if(c->requestEnabled(c->user,r)){if(count>=5)break;if(((const ScenarioEvent*)(const void*)r)->itemRuntimeValue)++count;}}
        button=AdvisorPolitical;entry=count==0?0xbf:count<3?0xbe:0xbc+(count<5);break;}
    case 11:button=AdvisorPopulation;entry=Add(Add(c->floodQuality(c->user),19)/20,0xc6);break;
    default:break;
    }
    Player(c)->adviceAdvisor=button;
    if(entry<0)return;
    const WindowDrawOperations*d=c->draw;
    d->greyRect(d->userData,X(c,32),Y(c,60),576,272,0);
    d->panel(d->userData,X(c,16),Y(c,144),38,11);
    c->multiline(c->user,61,entry,X(c,32),Y(c,160),612,c->g.fonts[0],0,*c->g.originX,*c->g.originY);
    d->centered(d->userData,13,1,X(c,16),Y(c,296),608,c->g.fonts[0],0,*c->g.originX,*c->g.originY);
    if(c->buttonVisible[button])d->imageButtons(d->userData,X(c,32),Y(c,272),c->buttons[button],1);
}
#undef P
