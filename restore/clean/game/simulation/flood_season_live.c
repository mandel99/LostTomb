#include "pharaoh/simulation/flood_season_live.h"
_Static_assert(offsetof(PharaohFloodWorld,lists)==0x32c64 && offsetof(PharaohFloodWorld,current_list)==0x32fac && offsetof(PharaohFloodWorld,progress)==0x32fb8,"native flood world layout");
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int32_t read_setting(const PharaohFloodWorld*w,unsigned offset){const uint8_t*p=(const uint8_t*)w+offset;return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static void write_setting(PharaohFloodWorld*w,unsigned offset,int32_t value){uint8_t*p=(uint8_t*)w+offset;uint32_t v=(uint32_t)value;for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(v>>(i*8));}
static PharaohFloat80 i32(const PharaohFloodSeasonNumeric*n,int32_t a){return n->from_int(n->user,a);}
static PharaohFloat80 f64(const PharaohFloodSeasonNumeric*n,double a){return n->from_double(n->user,a);}
static PharaohFloat80 prod(const PharaohFloodSeasonNumeric*n,PharaohFloat80 a,PharaohFloat80 b){return n->multiply(n->user,a,b);}
static PharaohFloat80 div80(const PharaohFloodSeasonNumeric*n,PharaohFloat80 a,PharaohFloat80 b){return n->divide(n->user,a,b);}
static int32_t tr(const PharaohFloodSeasonNumeric*n,PharaohFloat80 a){return n->truncate(n->user,a);}
static int valid_divisor(const PharaohFloodSeasonLive*c,int32_t a,int32_t b){if(!b||(a==INT32_MIN&&b==-1)){c->divide_fault(c->user);return 0;}return 1;}
void pharaoh_flood_season_update_live(const PharaohFloodSeasonLive*c){
    PharaohFloodWorld*w=c->world;const PharaohFloodSeasonNumeric*n=c->numeric;
    if(!w->has_floodplain){w->state=6;write_setting(w,0x32c54,0);return;}
    if(*c->tick==1&&w->state!=2){
        int32_t target=read_setting(w,0x32c5c),quality=read_setting(w,0x32c54);
        if(quality>target){int32_t step=add(quality,-5);write_setting(w,0x32c54,step>target?step:target);}
        else if(quality<target){int32_t step=add(quality,5);write_setting(w,0x32c54,step<target?step:target);}
    }
    int32_t yr=sub(*c->year,*c->scenario_start_year),season=read_setting(w,0x32c4c),length=w->progress;
    PharaohFloat80 year=i32(n,yr);
    int32_t base=tr(n,prod(n,year,f64(n,*c->year_scale)));
    PharaohFloat80 span=prod(n,i32(n,read_setting(w,0x32c60)),i32(n,length));
    span=prod(n,span,f64(n,0.01)); /* 56F598 */
    int32_t begin=add(add(mul(season,105)/100,base),15);
    int32_t end=add(add(read_setting(w,0x32c50),mul(length,2)),begin);
    int32_t transition=tr(n,span);
    int32_t day=add(mul(*c->month,16),*c->day),tick=*c->tick;
    int32_t ticks=add(mul(day,51),tick);
    int32_t time=add(tr(n,prod(n,year,f64(n,9792.0))),ticks); /* 56F680 */
    /* Original FST stores the exact integer time as binary64. */
    double time64=(double)time;
    PharaohFloat80 t=i32(n,time);
    int32_t previous=tr(n,div80(n,n->subtract(n->user,t,f64(n,1.0)),f64(n,25.0)));
    int32_t current=tr(n,div80(n,f64(n,time64),f64(n,25.0)));
    PharaohFloat80 diff=i32(n,sub(begin,current));
    PharaohFloat80 half=prod(n,f64(n,*c->year_scale),f64(n,0.5));
    if(n->compare_c0(n->user,half,diff)&1u){int32_t period=tr(n,f64(n,*c->year_scale));begin=sub(begin,period);end=sub(end,period);}
    w->season_month=season/30;
    int32_t before=sub(begin,current),after=sub(current,end),r;
    if(current<begin||current>=end){w->current_list=30;w->state=before>=0&&before<28?1:after>=0&&after<28?5:6;}
    else{
        if(current<add(begin,transition)){w->state=2;r=add(before,30);}
        else if(current<sub(end,transition)){w->state=3;r=sub(30,transition);}
        else{w->state=4;r=add(after,31);}
        r=add(r,-1);w->current_list=r<0?0:r>30?30:r;
    }
    if(current!=previous){
        if(current<begin||current>=end){if(before==49)c->farm_warning(c->user);else if(before==1)c->begin_flood(c->user,w);else if(after==1)pharaoh_floods_end(c->end_flood);}
        else if(current<add(begin,transition)||current>=sub(end,transition))*c->recalculate=1;
        else if(current==add(begin,length)){for(int i=0;i<30;++i)w->lists[i].recede_passes=0;}
    }
    if(current>=sub(end,length)){
        int32_t elapsed=add(length,after);if(elapsed<0)elapsed=add(elapsed,tr(n,f64(n,*c->year_scale)));
        int32_t sample=tr(n,div80(n,f64(n,time64),prod(n,f64(n,25.0),f64(n,0.16666666666666666)))); /* 56F688 */
        int32_t index=add(sample%6,mul(elapsed,6)),limit=mul(length,60),selected=index<=limit?index:limit;
        if(index<limit&&selected!=*c->last_recede_tick){
            *c->last_recede_tick=selected;
            if(!valid_divisor(c,selected,length))return;
            int32_t remainder=selected%length;if(remainder>=add(length,-1))remainder=add(length,-1);
            int32_t list=sub(w->current_list,remainder);
            if(list>=0&&list<w->current_list)c->clear_list(c->user,&w->lists[list]);
        }
        *c->recede_tick=index;
    }
    int32_t period=tr(n,f64(n,25.0));if(!valid_divisor(c,time,period))return;
    int32_t a=mul(time%period,100);if(!valid_divisor(c,a,period))return;
    int32_t percent=a/period;
    if(w->state==2||w->state==4){c->process_list(c->user,&w->lists[w->current_list],w->state==2?1u:0u,percent,0);*c->processed=0;}
}
