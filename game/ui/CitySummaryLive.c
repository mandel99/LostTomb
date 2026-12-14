#include "ui/CitySummaryLive.h"
#include "events/EventQueries.h"
#include "scenario/PlayerRecord.h"
#include "ui/WindowIds.h"
#include "ui/MilitaryAdvisor.h"
#include <stddef.h>
#include <limits.h>
#include <string.h>
#include "events/EventActions.h"
#include "city/MoodCauseIds.h"
#include "ui/AdvisorIds.h"
_Static_assert(offsetof(ScenarioEvent,itemRuntimeValue)==4 && offsetof(ScenarioEvent,state)==0x30,"native event fields");
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static const ScenarioPlayerRuntime *Player(const CitySummaryLive *c)
{return (const ScenarioPlayerRuntime *)(const void *)c->players+(size_t)*c->currentPlayer;}
static int32_t Font(const CitySummaryLive*c,int i){return c->g->fonts[i];}
#define Good FontF94
#define Normal FontHeading
#define BAD FontHighlight
static int32_t Dx(const CitySummaryLive*c){return Add(*c->g->textWidth,140);}
static void Label(const CitySummaryLive*c,int row,int group,int entry,int f,int x){
    c->draw->textRect(c->draw->userData,group,entry,c->rows[row-1].rect,f,0,x,0,*c->g->originX,*c->g->originY);
}
static void Heading(const CitySummaryLive*c,int row){Label(c,row,0x3d,row,Font(c,Normal),0);*c->g->textWidth=0;}
static void Msg(const CitySummaryLive*c,int row,int entry,int f){Label(c,row,0x3d,entry,f,140);}
static void Num(const CitySummaryLive*c,int row,int32_t value,const char*s,int f){c->numberRect(c->draw->userData,value,0x40,s,c->rows[row-1].rect,f,0,Dx(c),0);}
static int Divide(const CitySummaryLive*c,int32_t a,int32_t b,int32_t*out){
    if(b==0||(a==INT32_MIN&&b==-1)){c->divideFault(c->draw->userData);return 0;}*out=a/b;return 1;
}
void CitySummaryDrawLive(const CitySummaryLive*c){
    const WindowGlobals*g=c->g;const WindowDrawOperations*o=c->draw;void*u=o->userData;
    int32_t x=*g->originX,y=*g->originY,gap=Sub(5,*g->openTicks);
    *g->panelX=x;*g->panelY=y;*g->panelWidth=40;*g->panelHeight=24;
    if(gap>=5)return;
    if(gap>0){o->rect(u,Add(x,gap*16),Add(y,gap*8),(40-gap*2)*16,(24-gap*2)*16,0);return;}
    o->panel(u,x,y,40,24);
    o->sprite(u,Add(*c->portraitImage,11),Add(*g->panelX,10),Add(*g->panelY,10));
    o->text(u,0x3d,0,Add(*g->panelX,60),Add(*g->panelY,12),Font(c,FontTitle),0,*g->originX,*g->originY);
    o->text(u,0x3d,0xda,Add(*g->panelX,60),Add(*g->panelY,350),Font(c,FontNormal),0,*g->originX,*g->originY);
    o->innerPanel(u,Add(*g->panelX,32),Add(*g->panelY,60),36,17,*g->originX,*g->originY);
    for(int i=0;i<12;i++)o->sprite(u,*c->rowImage,Add(*g->panelX,40),Add(*g->panelY,67+20*i));
    int32_t a,b,v,e,f;
    Heading(c,1);a=Player(c)->happiness;
    if(a<=0){Msg(c,1,0x14,Font(c,BAD));b=Player(c)->sentimentLowMoodCause;if(b)Label(c,1,0x3d,Add(b,0x20),Font(c,BAD),Dx(c));}
    else if(a>=100)Msg(c,1,0x1f,Font(c,Good));
    else {f=Font(c,a<30?BAD:a<50?Normal:Good);Msg(c,1,a/10+0x15,f);if(Player(c)->happiness<50&&(b=Player(c)->sentimentLowMoodCause)!=LowMoodCauseNone)Label(c,1,0x3d,Add(b,0x1f),f,Dx(c));}
    Heading(c,2);a=Player(c)->migrationState;f=Font(c,Good);
    if(a==0){if(Add(Player(c)->kingdomSoldiersPresent,Player(c)->enemyPresenceTicks)>3){e=0x2b;f=Font(c,BAD);}
        else if(Player(c)->migrationNewcomers>=5)e=0x2c;
        else if(Player(c)->refusedImmigrantsToday==0&&Player(c)->roomInHouses>0){if(Player(c)->migrationPercentage>=80)e=0x2c;else{e=Add(Player(c)->noImmigrationCause,0x2e);f=Font(c,BAD);}}
        else{e=0x2d;f=Font(c,BAD);}}
    else if(a==1){e=Player(c)->refusedImmigrantsToday==0&&Player(c)->roomInHouses>0?Add(Player(c)->noImmigrationCause,0x35):0x34;f=Font(c,BAD);}
    else e=0x3b;
    Msg(c,2,e,f);
    Heading(c,3);a=Player(c)->unemploymentRate;b=Player(c)->laborUnfilled;f=Font(c,Good);
    if(a<=5&&b<=LowMoodCauseSlums)Msg(c,3,0x54,f);
    else {if(a>17){e=0x4c;f=Font(c,BAD);}else if(a>10){e=0x4d;f=Font(c,Normal);}else if(a>5)e=0x4e;else if(a>0)e=0x4f;else if(b>20){e=0x50;f=Font(c,BAD);}else if(b>10){e=0x51;f=Font(c,Normal);}else e=0x52;
        Msg(c,3,e,f);if(a>0)Num(c,3,Player(c)->unemploymentRate,c->percentSuffix,f);else if((b=Player(c)->laborUnfilled)>0){Num(c,3,b,c->numberSuffix,f);Label(c,3,8,0xd,f,Dx(c));}}
    Heading(c,4);
    if(*c->scenarioFlag)Msg(c,4,0x5e,Font(c,Good));
    else if((a=(int32_t)Player(c)->foodMonths)<=0)Msg(c,4,0x5f,Font(c,BAD));
    else {if(!Divide(c,Mul((int32_t)Player(c)->foodStoredTotal,100),Player(c)->foodMonthlyNeed,&v))return;
        if(v<50)Msg(c,4,0x60,Font(c,Normal));else{Msg(c,4,0x62,Font(c,Good));Num(c,4,(int32_t)Player(c)->foodMonths,c->numberSuffix,Font(c,Good));Label(c,4,8,5,Font(c,Good),Dx(c));}}
    f=Font(c,Good);Heading(c,5);e=0x12;
    if(Player(c)->population!=0){FoodSupplyQueryResult r=CityFoodSupplyQuery(c->food);if(r.status!=PercentageScaleValue){c->divideFault(u);return;}
        if(!Divide(c,Mul(r.value,100),Player(c)->population,&v))return;
        if(v>150)e=13;else if(v>110)e=14;else if(v>95)e=15;else if(v>85)e=16;else if(v>70){e=17;f=Font(c,Normal);}else f=Font(c,BAD);
    }else f=Font(c,BAD);
    Label(c,5,0x3d,e,f,Dx(c));
    Heading(c,6);a=Player(c)->healthRating;Msg(c,6,Add(a/10,0x67),Font(c,a<20?BAD:a<30?Normal:Good));
    Heading(c,7);int low=0,high=0,minimum=100;const int8_t*p=Player(c)->godMoods;
    for(int i=0;i<5;i++){int v0=p[i];if(v0<30)low++;if(v0<minimum)minimum=v0;}
    for(int i=0;i<5;i++){int v0=p[i];if(v0>70)high++;}
    f=Font(c,Good);if(low){e=0x7d+2*(4-(low>4?4:low));if(minimum<20){e++;f=Font(c,Normal);}}else e=0x85+(high>4?4:high);
    Msg(c,7,e,f);
    Heading(c,8);v=-1;f=Font(c,Good);a=Add((int32_t)Player(c)->taxesUncollected[1],(int32_t)Player(c)->taxesUncollected[0]);
    b=LowMoodCauseFood;if(a!=0&&!Divide(c,Add((int32_t)Player(c)->taxesCollected[1],(int32_t)Player(c)->taxesCollected[0]),a,&b))return;
    if(b<LowMoodCauseFood){e=0x97;f=Font(c,Normal);}else{a=Player(c)->treasury;b=Player(c)->treasuryCopy;if(a>b){e=0x98;v=Sub(a,b);}else if(a<b){e=0x9a;v=Sub(b,a);f=Font(c,Normal);}else e=0x99;}
    Msg(c,8,e,f);if(v!=-1)Num(c,8,v,c->moneySuffix,f);
    Heading(c,9);v=-1;a=Player(c)->crimeLevel;f=Font(c,Good);
    if(a>=10){e=0x9f;f=Font(c,BAD);v=Player(c)->criminals;}else if(a==0)e=0xa3;else{v=Player(c)->criminals;if(a<2)e=0xa2;else if(a<5)e=0xa1;else{e=0xa0;f=Font(c,Normal);}}
    Msg(c,9,e,f);if(v!=-1){Num(c,9,v,c->numberSuffix,f);Label(c,9,0x3d,0xa4,f,Dx(c));}
    int active=0,waiting=0,arrived=0;
    for(ScenarioEvent*t=ScenarioRequestNextActive(c->events,*c->eventCount,0);t;t=ScenarioRequestNextActive(c->events,*c->eventCount,t)){
        if(t->itemRuntimeValue==0x25){if(EventRecordIsEnabled0044d4c0((const uint8_t*)t))active=1;if(t->state==RequestReceived)waiting=1;if(t->state==RequestTroopsReturn||t->state==RequestTroopsReturnTooLate)arrived=1;}}
    Heading(c,10);f=Font(c,Good);
    if(Player(c)->kingdomSoldiersPresent){e=0xae;f=Font(c,BAD);}else if(Player(c)->enemyPresenceTicks){e=0xad;f=Font(c,BAD);}else if(MessageInvasionRunning(c->messages)){e=0xac;f=Font(c,BAD);}else if(arrived||waiting)e=0xb0;else if(active)e=0xaf;else e=Player(c)->soldiers>=0?0xab:0xaa;
    Label(c,10,0x3d,e,f,Dx(c));
    a=0;
    for(ScenarioEvent*t=ScenarioRequestNextActive(c->events,*c->eventCount,0);t;t=ScenarioRequestNextActive(c->events,*c->eventCount,t)){
        if(EventRecordIsEnabled0044d4c0((const uint8_t*)t)){if(a>=5)break;if(t->itemRuntimeValue!=0)a++;}}
    f=Font(c,Good);Heading(c,11);Msg(c,11,a==0?0xbb:a<=2?0xba:a<=4?0xb9:0xb8,f);
    Heading(c,12);v=Add(FloodManagerGetFloodQuality(c->flood,c->buildings,*c->osirisComplexId,*c->osirisComplexCount),19)/20;
    Msg(c,12,Add(v,0xc0),Font(c,v==0?BAD:v==1?Normal:Good));
    if(v!=0)Msg(c,13,Add(Add((*c->floodMonth%30)/15,0xc2),Mul(*c->floodPhase,2)),Font(c,Good));
}

int32_t CitySummaryAdviceLive(const CitySummaryLive *c,
    const RequestListOperations *requests,int32_t row,int32_t *advisorCell,
    const uint8_t *menuFlags,ImageButtonRecord *const *advisorButtons)
{
    const WindowGlobals *g=c->g;const WindowDrawOperations *o=c->draw;void *u=o->userData;
    int32_t e=-1,adv=AdvisorNone,v=0,w;
    switch(row){
    case 0:
        switch(Player(c)->sentimentLowMoodCause){case LowMoodCauseFood:case LowMoodCauseSlums:adv=AdvisorPopulation;break;case LowMoodCauseJobs:case LowMoodCauseWages:adv=AdvisorLabor;break;case LowMoodCauseTaxes:adv=AdvisorFinance;break;default:break;}
        if(Player(c)->happiness<0x32) e=Add(Player(c)->sentimentLowMoodCause,0x25);
        else if(Player(c)->happiness<100){e=0x2a;adv=AdvisorNone;}
        break;
    case 1:
        e=Player(c)->noImmigrationCause;
        if(e==LowMoodCauseNone||e==LowMoodCauseFood) adv=AdvisorLabor; else if(e==LowMoodCauseJobs||e==LowMoodCauseTaxes) adv=AdvisorPopulation;
        if(Player(c)->migrationState==1){
            if(Add(Player(c)->kingdomSoldiersPresent,Player(c)->enemyPresenceTicks)<4){
                if(Player(c)->migrationNewcomers<5){
                    if(Player(c)->refusedImmigrantsToday==0&&Player(c)->roomInHouses>0){
                        if(Player(c)->migrationPercentage<0x50) e=Add(e,0x3d); else {e=0x44;adv=AdvisorNone;}
                    }else{e=0x3c;adv=AdvisorPopulation;}
                }else{e=0x44;adv=AdvisorNone;}
            }else e=-1;
        }else if(Player(c)->migrationState==0){
            if(Player(c)->refusedImmigrantsToday==0&&Player(c)->roomInHouses>0) e=Add(e,0x46); else {adv=AdvisorPopulation;e=0x45;}
        }else{e=0x43;adv=AdvisorNone;}
        break;
    case 2:
        adv=AdvisorLabor;v=Player(c)->unemploymentRate;w=Player(c)->laborUnfilled;
        if(v>=0x12) e=0x55; else if(v>=0xb) e=0x56; else if(v>=6) e=0x57; else if(v>=1) e=0x58;
        else if(w>=0x15) e=0x59; else if(w>=0xb) e=0x5a; else if(w>=6) e=0x5b; else if(w>0) e=0x5c;
        if(v<6&&w<6) e=0x5d;
        break;
    case 3:
        adv=AdvisorPopulation;
        if((int32_t)Player(c)->foodMonths<1) e=99;
        else{
            if(!Divide(c,Mul((int32_t)Player(c)->foodStoredTotal,100),Player(c)->foodMonthlyNeed,&v)) return 0;
            e=v<0x32?100:0x65+((int32_t)Player(c)->foodMonths>0);
        }
        break;
    case 4:
        adv=AdvisorPopulation;
        if(Player(c)->population==0) e=0xd4;
        else{
            const FoodSupplyQueryResult r=CityFoodSupplyQuery(c->food);
            if(r.status!=PercentageScaleValue){c->divideFault(u);return 0;}
            if(!Divide(c,Mul(r.value,100),Player(c)->population,&v)) return 0;
            e=v>0x96?0xd9:v>0x6e?0xd8:v>0x5f?0xd7:v>0x55?0xd6:v>=0x47?0xd5:0xd4;
        }
        break;
    case 5:
        adv=AdvisorHealth;
        if(!Divide(c,Player(c)->healthRating,10,&v)) return 0;
        e=Add(v,0x72);
        break;
    case 6:{
        int32_t low=0,high=0;int8_t least=100;
        adv=AdvisorReligion;
        for(unsigned i=0;i<5;++i){
            const int8_t m=Player(c)->godMoods[i];
            if(m<40) ++low;
            if(m<least) least=m;
        }
        for(unsigned i=0;i<5;++i) if(Player(c)->godMoods[i]>60) ++high;
        if(low==0){if(high==0) e=0x92; else if(high==1) e=0x93; else if(high==2) e=0x94;}
        else if(low<4){
            if(low==3) e=0x8c+(least<20); else if(low==2) e=0x8e+(least<20); else if(low==1) e=0x90+(least<20);
        }else e=0x8a+(least<20);
        break;}
    case 7:{
        const int32_t d=Add((int32_t)Player(c)->taxesUncollected[1],(int32_t)Player(c)->taxesUncollected[0]);
        adv=AdvisorFinance;
        if(d!=0&&!Divide(c,Add((int32_t)Player(c)->taxesCollected[1],(int32_t)Player(c)->taxesCollected[0]),d,&v)) return 0;
        if(d==0||v>0){
            if(Player(c)->treasuryCopy<Player(c)->treasury) e=0x9c;
            else e=0x9d+(Player(c)->treasury<Player(c)->treasuryCopy);
        }else e=0x9b;
        break;}
    case 8:
        adv=AdvisorFinance;v=Player(c)->crimeLevel;
        if(v>=10) e=0xa5; else if(v==0) e=0xa9; else if(v<2) e=0xa8; else e=0xa6+(v<5);
        break;
    case 9:{
        uint8_t war=0,threat=0,enabled=0;
        for(const uint8_t *q=requests->next(requests->userData,NULL);q!=NULL;
            q=requests->next(requests->userData,q)){
            const ScenarioEvent *const request=(const ScenarioEvent *)(const void *)q;
            const int16_t type=request->itemRuntimeValue;
            int16_t state;
            if(type!=0x25) continue;
            if(requests->isEnabled(requests->userData,q)) enabled=1;
            state=request->state;
            if(state==5) threat=1;
            if(state==6||state==7) war=1;
        }
        adv=AdvisorMilitary;
        if(Player(c)->kingdomSoldiersPresent!=0) e=0xb5;
        else if(Player(c)->enemyPresenceTicks!=0) e=0xb4;
        else if(MessageInvasionRunning(c->messages)!=0) e=0xb3;
        else if(war||threat) e=0xb7;
        else if(enabled) e=0xb6;
        else e=0xb1+(Player(c)->soldiers>=0);
        break;}
    case 10:{
        int32_t n=0;
        for(const uint8_t *q=requests->next(requests->userData,NULL);q!=NULL;
            q=requests->next(requests->userData,q)){
            if(!requests->isEnabled(requests->userData,q)) continue;
            if(n>=5) break;
            const int16_t type=((const ScenarioEvent *)(const void *)q)->itemRuntimeValue;
            if(type!=0) ++n;
        }
        adv=AdvisorPolitical;
        e=n==0?0xbf:n<=2?0xbe:0xbc+(n<=4);
        break;}
    case 11:
        adv=AdvisorPopulation;
        e=Add(Add(FloodManagerGetFloodQuality(c->flood,c->buildings,
            *c->osirisComplexId,*c->osirisComplexCount),0x13)/0x14,0xc6);
        break;
    default:break;
    }
    *advisorCell=adv;
    if(e<LowMoodCauseNone) return 1;
    o->greyRect(u,Add(*g->panelX,0x20),Add(*g->panelY,0x3c),0x240,0x110,0);
    o->panel(u,Add(*g->panelX,0x10),Add(*g->panelY,0x90),0x26,0xb);
    c->multiline(u,0x3d,e,Add(*g->panelX,0x20),Add(*g->panelY,0xa0),0x264,g->fonts[0],0,*g->originX,*g->originY);
    o->centered(u,0xd,1,Add(*g->panelX,0x10),Add(*g->panelY,0x128),0x260,g->fonts[0],0,*g->originX,*g->originY);
    if(menuFlags[adv]!=0)
        o->imageButtons(u,Add(*g->panelX,0x20),Add(*g->panelY,0x110),advisorButtons[adv],1);
    return 1;
}
