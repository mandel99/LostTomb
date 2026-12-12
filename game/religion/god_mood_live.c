#include "pharaoh/religion/god_mood_live.h"
#include "pharaoh/religion/building_types.h"
#include "pharaoh/scenario/player_record.h"
static PharaohScenarioPlayerRuntime *player(const PharaohGodMoodLive*c){return (PharaohScenarioPlayerRuntime *)(void *)c->players+*c->current_player;}
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
/* Low bytes of 5 DWORDs at each original table address in .rdata. */
static const uint8_t happy[4][5]={{6,4,2,1,1},{3,2,1,1,0},{2,1,0,0,0},{0,0,0,0,0}}; /* 56F720,734,748,75C */
static const uint8_t wrath[4][5]={{0,0,0,0,0},{0,0,0,1,2},{0,1,1,2,3},{1,1,2,4,5}}; /* 56F784,798,7AC,7C0 */
void pharaoh_city_gods_update_mood_live(const PharaohGodMoodLive*c,int32_t advance){
    PharaohScenarioPlayerRuntime*p=player(c);
    if(!*c->scenario_mode&&!c->tutorial_flags[0]){for(int i=0;i<5;i++){p->god_moods[i]=30;p->god_displayed_moods[i]=30;}return;}
    for(int i=0;i<5;i++)if(c->god_status[i])p->god_moods[i]=(int8_t)c->god_coverage[i];
    for(int i=0;i<5;i++)if(c->god_status[i]){int32_t v=p->god_months_since_festival[i];if(v>40)v=40;p->god_moods[i]=(int8_t)(p->god_moods[i]+12u-(uint32_t)v);}
    int32_t pop=p->population,minimum=pop<400?50:pop<450?40:pop<500?30:pop<550?20:pop<600?10:0,maximum=100-minimum;
    for(int i=0;i<5;i++)if(c->god_status[i]){int8_t*t=&p->god_moods[i];if((int8_t)*t>100)*t=100;if((int8_t)*t<minimum)*t=(int8_t)minimum;if((int8_t)*t>maximum)*t=(int8_t)maximum;}
    if(!advance)return;
    uint8_t mode=*c->warning_mode;int32_t scenario=*c->scenario_mode;
    for(int i=0;i<5;i++)if(c->god_status[i]){int8_t*m=&p->god_displayed_moods[i];int8_t target=(int8_t)p->god_moods[i];if((int8_t)*m>target)--*m;else if((int8_t)*m<target)++*m;
        if(!*c->warning_text&&!scenario&&!mode&&(int8_t)*m<50)*m=50;}
    int32_t god=(int32_t)pharaoh_crt_random_next(c->random)%5;p=player(c);
    if(god<=4&&c->god_status[god]){int8_t m=(int8_t)p->god_displayed_moods[god];int8_t*w=&p->god_wrath_bolts[god],*h=&p->god_happy_ankhs[god];
        if(m>50){int k=m>=90?0:m>=80?1:m>=70?2:3;*h=(int8_t)(*h+happy[k][*c->difficulty]);*w=0;}
        else if(m==50)*w=0;
        else{int k=m>30?0:m>20?1:m>10?2:3;*h=0;*w=(int8_t)(*w+wrath[k][*c->difficulty]);}
        if((int8_t)*w>=50)*w=50;if((int8_t)*h>=50)*h=50;
    }
    for(int i=0;i<5;i++){if((int8_t)p->god_displayed_moods[i]<50)p->god_happy_ankhs[i]=0;if((int8_t)p->god_displayed_moods[i]>50)p->god_wrath_bolts[i]=0;}
    if(!*c->scenario_mode&&*c->warning_text==*c->tutorial_text&&!c->tutorial_flags[1]&&c->tutorial_flags[0]&&(int8_t)p->god_displayed_moods[4]>=40)c->tutorial_complete(c->user,5);
    if(*c->day!=0)return;
    c->decrease_effect_timers(c->user);p=player(c);
    if(p->temple_complex_enabled==0){for(int i=0;i<5;i++)if(c->god_status[i]==2)p->god_moods[i]=(int8_t)(((int8_t)p->god_moods[i]*98+50)/100);}
    else for(int i=0;i<5;i++)if(c->god_status[i]){
        p=player(c);int32_t type=pharaoh_religion_building_type_for_god(i,PHARAOH_GOD_BUILDING_TEMPLE_COMPLEX);
        int32_t factor=c->buildings[p->temple_complex_building_id].building_type==type?115:c->god_status[i]==2?90:c->god_status[i]==1?95:0;
        if(factor)p->god_moods[i]=(int8_t)(((int8_t)p->god_moods[i]*factor+50)/100);
    }
    for(int i=0;i<5;i++)if(c->god_status[i]){int8_t*t=&player(c)->god_moods[i];if((int8_t)*t>100)*t=100;if((int8_t)*t<minimum)*t=(int8_t)minimum;}
    p=player(c);for(int i=0;i<5;i++)if(c->god_status[i]){int32_t*t=&p->god_months_since_festival[i];*t=add(*t,1);}
    /* Native CRT rand returns 0..32767, so god>4 is unreachable with that owner. */
    if(god>4&&c->select_angriest(c->user))god=add(player(c)->angriest_god,-1);
    if(!*c->effects_enabled)return;
    int32_t r=(int32_t)pharaoh_crt_random_next(c->random)%3;c->apply_effect(c->user,god,r,-1);
    p=player(c);int32_t low=100;for(int i=0;i<5;i++)if(c->god_status[i]&&(int8_t)p->god_displayed_moods[i]<low)low=(int8_t)p->god_displayed_moods[i];
    int32_t delay=p->god_low_mood_delay;if(delay)p->god_low_mood_delay=add(delay,-1);else if(low<30)p->god_low_mood_delay=20;
}
