#include "simulation/FloodSeasonLive.h"
#include "simulation/FloodStateIds.h"
_Static_assert(offsetof(FloodWorld,lists)==0x32c64 && offsetof(FloodWorld,currentList)==0x32fac && offsetof(FloodWorld,progress)==0x32fb8,"native flood world layout");
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static Float80 I32(const FloodSeasonNumeric*n,int32_t a){return n->fromInt(n->user,a);}
static Float80 F64(const FloodSeasonNumeric*n,double a){return n->fromDouble(n->user,a);}
static Float80 Prod(const FloodSeasonNumeric*n,Float80 a,Float80 b){return n->multiply(n->user,a,b);}
static Float80 Div80(const FloodSeasonNumeric*n,Float80 a,Float80 b){return n->divide(n->user,a,b);}
static int32_t Tr(const FloodSeasonNumeric*n,Float80 a){return n->truncate(n->user,a);}
static int ValidDivisor(const FloodSeasonLive*c,int32_t a,int32_t b){if(!b||(a==INT32_MIN&&b==-1)){c->divideFault(c->user);return 0;}return 1;}
void FloodSeasonUpdateLive(const FloodSeasonLive*c){
    FloodWorld*w=c->world;const FloodSeasonNumeric*n=c->numeric;
    if(!w->hasFloodplain){w->state=FloodStateNone;w->settings.quality=0;return;}
    if(*c->tick==1&&w->state!=FloodStateRising){
        int32_t target=w->settings.nextQuality,quality=w->settings.quality;
        if(quality>target){int32_t step=Add(quality,-5);w->settings.quality=step>target?step:target;}
        else if(quality<target){int32_t step=Add(quality,5);w->settings.quality=step<target?step:target;}
    }
    int32_t yr=Sub(*c->year,*c->scenarioStartYear),season=w->settings.season,length=w->progress;
    Float80 year=I32(n,yr);
    int32_t base=Tr(n,Prod(n,year,F64(n,*c->yearScale)));
    Float80 span=Prod(n,I32(n,w->settings.lastQuality),I32(n,length));
    span=Prod(n,span,F64(n,0.01)); /* 56F598 */
    int32_t begin=Add(Add(Mul(season,105)/100,base),15);
    int32_t end=Add(Add(w->settings.duration,Mul(length,2)),begin);
    int32_t transition=Tr(n,span);
    int32_t day=Add(Mul(*c->month,16),*c->day),tick=*c->tick;
    int32_t ticks=Add(Mul(day,51),tick);
    int32_t time=Add(Tr(n,Prod(n,year,F64(n,9792.0))),ticks); /* 56F680 */
    /* Original FST stores the exact integer time as binary64. */
    double time64=(double)time;
    Float80 t=I32(n,time);
    int32_t previous=Tr(n,Div80(n,n->subtract(n->user,t,F64(n,1.0)),F64(n,25.0)));
    int32_t current=Tr(n,Div80(n,F64(n,time64),F64(n,25.0)));
    Float80 diff=I32(n,Sub(begin,current));
    Float80 half=Prod(n,F64(n,*c->yearScale),F64(n,0.5));
    if(n->compareC0(n->user,half,diff)&1u){int32_t period=Tr(n,F64(n,*c->yearScale));begin=Sub(begin,period);end=Sub(end,period);}
    w->seasonMonth=season/30;
    int32_t before=Sub(begin,current),after=Sub(current,end),r;
    if(current<begin||current>=end){w->currentList=30;w->state=before>=0&&before<28?FloodStateImminent:after>=0&&after<28?FloodStateEnded:FloodStateNone;}
    else{
        if(current<Add(begin,transition)){w->state=FloodStateRising;r=Add(before,30);}
        else if(current<Sub(end,transition)){w->state=FloodStateCrest;r=Sub(30,transition);}
        else{w->state=FloodStateReceding;r=Add(after,31);}
        r=Add(r,-1);w->currentList=r<0?0:r>30?30:r;
    }
    if(current!=previous){
        if(current<begin||current>=end){if(before==49)c->farmWarning(c->user);else if(before==1)c->beginFlood(c->user,w);else if(after==1)FloodsEnd(c->endFlood);}
        else if(current<Add(begin,transition)||current>=Sub(end,transition))*c->recalculate=1;
        else if(current==Add(begin,length)){for(int i=0;i<30;++i)w->lists[i].recedePasses=0;}
    }
    if(current>=Sub(end,length)){
        int32_t elapsed=Add(length,after);if(elapsed<0)elapsed=Add(elapsed,Tr(n,F64(n,*c->yearScale)));
        int32_t sample=Tr(n,Div80(n,F64(n,time64),Prod(n,F64(n,25.0),F64(n,0.16666666666666666)))); /* 56F688 */
        int32_t index=Add(sample%6,Mul(elapsed,6)),limit=Mul(length,60),selected=index<=limit?index:limit;
        if(index<limit&&selected!=*c->lastRecedeTick){
            *c->lastRecedeTick=selected;
            if(!ValidDivisor(c,selected,length))return;
            int32_t remainder=selected%length;if(remainder>=Add(length,-1))remainder=Add(length,-1);
            int32_t list=Sub(w->currentList,remainder);
            if(list>=0&&list<w->currentList)c->clearList(c->user,&w->lists[list]);
        }
        *c->recedeTick=index;
    }
    int32_t period=Tr(n,F64(n,25.0));if(!ValidDivisor(c,time,period))return;
    int32_t a=Mul(time%period,100);if(!ValidDivisor(c,a,period))return;
    int32_t percent=a/period;
    if(w->state==FloodStateRising||w->state==FloodStateReceding){c->processList(c->user,&w->lists[w->currentList],w->state==FloodStateRising?1u:0u,percent,0);*c->processed=0;}
}
