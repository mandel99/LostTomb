#include "pharaoh/city/sentiment_update_live.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohBuildingTypeRecord)==264 && offsetof(PharaohBuildingTypeRecord,subtype)==0x12,"building layout");
_Static_assert(offsetof(PharaohHouseModel,food_types)==0x28 && offsetof(PharaohHouseModel,crime_growth)==0x3c,"house model fields");
static uint8_t *player(const PharaohSentimentUpdateLive*c){return c->players+(uint32_t)*c->current_player*0x49d8u;}
static int32_t read32(const uint8_t*p){return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static void write32(uint8_t*p,int32_t n){uint32_t v=(uint32_t)n;for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
#define P(o) read32(p+(o))
#define PUT32(o,v) write32(p+(o),(v))
void pharaoh_city_sentiment_update_live(const PharaohSentimentUpdateLive*c){
    int32_t wage=c->wage_bonus(c->user),pop=c->house_population(c->user,*c->current_player);uint8_t*p=player(c);
    if(pop<P(0x24)){c->remove_census(c->user,*c->current_player,sub(P(0x24),pop));p=player(c);}
    int32_t tax=P(0x2c38);tax=tax?add(tax,10)/10:0;if(tax>10)tax=10;
    int32_t tax_effect=c->tax_mood[add((int32_t)((uint32_t)P(8)*11u),tax)];
    int32_t v=sub(sub(P(0x2c08),P(0x2c0c)),wage),wage_effect=v<0?(v/2?v/2:-1):v>=8?4:v>=5?3:v>=2?2:v>0?1:0;
    PUT32(0x4638,P(0x2c08));v=P(0x2bfc);int32_t labor_effect=v>=26?-3:v>=18?-2:v>=11?-1:v<5;PUT32(0x4534,v);
    int32_t housing=0;if(p[0x468b]){housing=c->housing_mood(c->user);p=player(c);p[0x468b]=0;}else p[0x468b]=1;
    int32_t food_count=0,house_count=0,food_sum=0,housing_sum=0,food_effect=0,housing_effect=0;
    int32_t difficulty=*c->difficulty;
    for(int id=1;id<4000;id++){
        PharaohBuildingTypeRecord*b=c->buildings+id;uint8_t*r=(uint8_t*)b;
        if(b->state!=1||!b->house_size)continue;
        if(!b->house_population){r[0xc2]=(uint8_t)(c->base_mood[difficulty]+10u);continue;}
        if(P(0x24)<300){food_effect=labor_effect=tax_effect=wage_effect=housing_effect=0;r[0xc2]=(uint8_t)(c->base_mood[difficulty]+(P(0x24)<200?10u:0u));write32(r+0xe4,0);continue;}
        const PharaohHouseModel*m=c->models+b->subtype;
        write32(r+0xe4,add(read32(r+0xe4),m->crime_growth));r[0xc2]=(uint8_t)(r[0xc2]+(uint32_t)labor_effect+(uint32_t)wage_effect+(uint32_t)tax_effect);++house_count;
        food_effect=housing_effect=0;
        if(m->food_types==0){housing_sum=add(housing_sum,housing);r[0xbc]=0;housing_effect=housing;}
        else{++food_count;if(r[0x7f]>=2){food_effect=2;r[0xbc]=0;}else if(r[0x7f]==1){food_effect=1;r[0xbc]=0;}else{++r[0xbc];if(r[0xbc]>3)r[0xbc]=3;food_effect=r[0xbc]>=3?-3:r[0xbc]>=2?-2:-1;}food_sum=add(food_sum,food_effect);}
        r[0xc2]=(uint8_t)(r[0xc2]+(uint32_t)housing_effect+(uint32_t)food_effect);
        if((int8_t)r[0xc2]<0)r[0xc2]=0;if((int8_t)r[0xc2]>100)r[0xc2]=100;difficulty=*c->difficulty;
    }
    if(food_count)food_effect=food_sum/food_count;if(house_count)housing_effect=housing_sum/house_count;
    int32_t count=0,sum=0;for(int id=1;id<4000;id++){const PharaohBuildingTypeRecord*b=c->buildings+id;if(b->state==1&&b->house_size&&b->house_population){++count;sum=add(sum,(int8_t)((const uint8_t*)b)[0xc2]);}}
    if(!count)PUT32(0x10,60);else{PUT32(0x10,sum/count);if((p[0x4478]||p[0x4479])&&pharaoh_building_group_index(c->buildings,P(0x472c))==4){p=player(c);if(pharaoh_temple_upgrade_present(c->buildings,P(0x472c),2)){p=player(c);v=add(P(0x10),10);PUT32(0x10,v>=100?100:v);}}}
    p=player(c);int32_t worst=0;int32_t effects[]={food_effect,labor_effect,tax_effect,wage_effect,housing_effect};
    for(int i=0;i<5;i++)if(effects[i]<worst){worst=effects[i];PUT32(0x4540,i+1);}
    if((*c->warning_mode>=2||*c->scenario_mode)&&P(0x4538)/10!=P(0x10)/10&&P(0x24)>300){
        int32_t mood=P(0x10),reason=P(0x4540),message=mood<=0?0x69:mood>=100?0x74:mood/10+0x6a,detail=(mood<50&&reason!=0)?add(reason,0x74):0;
        if(message)c->post_warning(c->user,message,0,0);if(detail)c->post_warning(c->user,detail,0,0);
    }
    p=player(c);PUT32(0x4538,P(0x10));
}
#undef P
#undef PUT32
