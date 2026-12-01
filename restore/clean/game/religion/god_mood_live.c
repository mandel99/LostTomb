#include "pharaoh/religion/god_mood_live.h"
#include "pharaoh/religion/building_types.h"
static uint8_t *player(const PharaohGodMoodLive*c){return c->players+(uint32_t)*c->current_player*0x49d8u;}
static int32_t read32(const uint8_t*p){return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static void write32(uint8_t*p,int32_t n){uint32_t v=(uint32_t)n;for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
/* Low bytes of 5 DWORDs at each original table address in .rdata. */
static const uint8_t happy[4][5]={{6,4,2,1,1},{3,2,1,1,0},{2,1,0,0,0},{0,0,0,0,0}}; /* 56F720,734,748,75C */
static const uint8_t wrath[4][5]={{0,0,0,0,0},{0,0,0,1,2},{0,1,1,2,3},{1,1,2,4,5}}; /* 56F784,798,7AC,7C0 */
void pharaoh_city_gods_update_mood_live(const PharaohGodMoodLive*c,int32_t advance){
    uint8_t*p=player(c);
    if(!*c->scenario_mode&&!c->tutorial_flags[0]){for(int i=0;i<5;i++){p[0x4390+i]=30;p[0x439a+i]=30;}return;}
    for(int i=0;i<5;i++)if(c->god_status[i])p[0x4390+i]=(uint8_t)c->god_coverage[i];
    for(int i=0;i<5;i++)if(c->god_status[i]){int32_t v=read32(p+0x43e0+4*i);if(v>40)v=40;p[0x4390+i]=(uint8_t)(p[0x4390+i]+12u-(uint32_t)v);}
    int32_t pop=read32(p+0x24),minimum=pop<400?50:pop<450?40:pop<500?30:pop<550?20:pop<600?10:0,maximum=100-minimum;
    for(int i=0;i<5;i++)if(c->god_status[i]){uint8_t*t=p+0x4390+i;if((int8_t)*t>100)*t=100;if((int8_t)*t<minimum)*t=(uint8_t)minimum;if((int8_t)*t>maximum)*t=(uint8_t)maximum;}
    if(!advance)return;
    uint8_t mode=*c->warning_mode;int32_t scenario=*c->scenario_mode;
    for(int i=0;i<5;i++)if(c->god_status[i]){uint8_t*m=p+0x439a+i;int8_t target=(int8_t)p[0x4390+i];if((int8_t)*m>target)--*m;else if((int8_t)*m<target)++*m;
        if(!*c->warning_text&&!scenario&&!mode&&(int8_t)*m<50)*m=50;}
    int32_t god=(int32_t)pharaoh_crt_random_next(c->random)%5;p=player(c);
    if(god<=4&&c->god_status[god]){int8_t m=(int8_t)p[0x439a+god];uint8_t*w=p+0x43a4+god,*h=p+0x4816+god;
        if(m>50){int k=m>=90?0:m>=80?1:m>=70?2:3;*h=(uint8_t)(*h+happy[k][*c->difficulty]);*w=0;}
        else if(m==50)*w=0;
        else{int k=m>30?0:m>20?1:m>10?2:3;*h=0;*w=(uint8_t)(*w+wrath[k][*c->difficulty]);}
        if((int8_t)*w>=50)*w=50;if((int8_t)*h>=50)*h=50;
    }
    for(int i=0;i<5;i++){if((int8_t)p[0x439a+i]<50)p[0x4816+i]=0;if((int8_t)p[0x439a+i]>50)p[0x43a4+i]=0;}
    if(!*c->scenario_mode&&*c->warning_text==*c->tutorial_text&&!c->tutorial_flags[1]&&c->tutorial_flags[0]&&(int8_t)p[0x439e]>=40)c->tutorial_complete(c->user,5);
    if(*c->day!=0)return;
    c->decrease_effect_timers(c->user);p=player(c);
    if(!p[0x4478]&&!p[0x4479]){for(int i=0;i<5;i++)if(c->god_status[i]==2)p[0x4390+i]=(uint8_t)(((int8_t)p[0x4390+i]*98+50)/100);}
    else for(int i=0;i<5;i++)if(c->god_status[i]){
        p=player(c);int32_t type=pharaoh_religion_building_type_for_god(i,PHARAOH_GOD_BUILDING_TEMPLE_COMPLEX);
        int32_t factor=c->buildings[read32(p+0x472c)].building_type==type?115:c->god_status[i]==2?90:c->god_status[i]==1?95:0;
        if(factor)p[0x4390+i]=(uint8_t)(((int8_t)p[0x4390+i]*factor+50)/100);
    }
    for(int i=0;i<5;i++)if(c->god_status[i]){uint8_t*t=player(c)+0x4390+i;if((int8_t)*t>100)*t=100;if((int8_t)*t<minimum)*t=(uint8_t)minimum;}
    p=player(c);for(int i=0;i<5;i++)if(c->god_status[i]){uint8_t*t=p+0x43e0+4*i;write32(t,add(read32(t),1));}
    /* Native CRT rand returns 0..32767, so god>4 is unreachable with that owner. */
    if(god>4&&c->select_angriest(c->user))god=add(read32(player(c)+0x4408),-1);
    if(!*c->effects_enabled)return;
    int32_t r=(int32_t)pharaoh_crt_random_next(c->random)%3;c->apply_effect(c->user,god,r,-1);
    p=player(c);int32_t low=100;for(int i=0;i<5;i++)if(c->god_status[i]&&(int8_t)p[0x439a+i]<low)low=(int8_t)p[0x439a+i];
    int32_t delay=read32(p+0x45d8);if(delay)write32(p+0x45d8,add(delay,-1));else if(low<30)write32(p+0x45d8,20);
}
