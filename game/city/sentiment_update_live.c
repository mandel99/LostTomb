#include "pharaoh/city/sentiment_update_live.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"
_Static_assert(sizeof(PharaohBuildingTypeRecord)==264 && offsetof(PharaohBuildingTypeRecord,subtype)==0x12,"building layout");
_Static_assert(offsetof(PharaohHouseModel,food_types)==0x28 && offsetof(PharaohHouseModel,crime_growth)==0x3c,"house model fields");
static PharaohScenarioPlayerRuntime *player(const PharaohSentimentUpdateLive*c){return (PharaohScenarioPlayerRuntime*)(void*)c->players+*c->current_player;}
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
void pharaoh_city_sentiment_update_live(const PharaohSentimentUpdateLive*c){
    int32_t wage=c->wage_bonus(c->user),pop=c->house_population(c->user,*c->current_player);PharaohScenarioPlayerRuntime*p=player(c);
    if(pop<p->population){c->remove_census(c->user,*c->current_player,sub(p->population,pop));p=player(c);}
    int32_t tax=(int32_t)p->tax_coverage[2];tax=tax?add(tax,10)/10:0;if(tax>10)tax=10;
    int32_t tax_effect=c->tax_mood[add((int32_t)((uint32_t)p->tax_rate*11u),tax)];
    int32_t v=sub(sub((int32_t)p->wage_rate,p->wage_rate_kingdom),wage),wage_effect=v<0?(v/2?v/2:-1):v>=8?4:v>=5?3:v>=2?2:v>0?1:0;
    p->sentiment_wage_rate=(int32_t)p->wage_rate;v=p->unemployment_rate;int32_t labor_effect=v>=26?-3:v>=18?-2:v>=11?-1:v<5;p->sentiment_unemployment=v;
    int32_t housing=0;if(p->sentiment_housing_due){housing=c->housing_mood(c->user);p=player(c);p->sentiment_housing_due=0;}else p->sentiment_housing_due=1;
    int32_t food_count=0,house_count=0,food_sum=0,housing_sum=0,food_effect=0,housing_effect=0;
    int32_t difficulty=*c->difficulty;
    for(int id=1;id<4000;id++){
        PharaohBuildingTypeRecord*b=c->buildings+id;
        if(b->state!=BuildingStateInUse||!b->house_size)continue;
        if(!b->house_population){b->house_sentiment=(int8_t)(uint8_t)(c->base_mood[difficulty]+10u);continue;}
        if(p->population<300){food_effect=labor_effect=tax_effect=wage_effect=housing_effect=0;b->house_sentiment=(int8_t)(uint8_t)(c->base_mood[difficulty]+(p->population<200?10u:0u));b->house_crime_risk=0;continue;}
        const PharaohHouseModel*m=c->models+b->subtype;
        b->house_crime_risk=add(b->house_crime_risk,m->crime_growth);b->house_sentiment=(int8_t)(uint8_t)((uint8_t)b->house_sentiment+(uint32_t)labor_effect+(uint32_t)wage_effect+(uint32_t)tax_effect);++house_count;
        food_effect=housing_effect=0;
        if(m->food_types==0){housing_sum=add(housing_sum,housing);b->house_hunger_months=0;housing_effect=housing;}
        else{++food_count;if(b->house_food_variety>=2){food_effect=2;b->house_hunger_months=0;}else if(b->house_food_variety==1){food_effect=1;b->house_hunger_months=0;}else{++b->house_hunger_months;if(b->house_hunger_months>3)b->house_hunger_months=3;food_effect=b->house_hunger_months>=3?-3:b->house_hunger_months>=2?-2:-1;}food_sum=add(food_sum,food_effect);}
        b->house_sentiment=(int8_t)(uint8_t)((uint8_t)b->house_sentiment+(uint32_t)housing_effect+(uint32_t)food_effect);
        if(b->house_sentiment<0)b->house_sentiment=0;if(b->house_sentiment>100)b->house_sentiment=100;difficulty=*c->difficulty;
    }
    if(food_count)food_effect=food_sum/food_count;if(house_count)housing_effect=housing_sum/house_count;
    int32_t count=0,sum=0;for(int id=1;id<4000;id++){const PharaohBuildingTypeRecord*b=c->buildings+id;if(b->state==BuildingStateInUse&&b->house_size&&b->house_population){++count;sum=add(sum,b->house_sentiment);}}
    if(!count)p->happiness=60;else{p->happiness=sum/count;if(p->temple_complex_enabled&&pharaoh_building_group_index(c->buildings,p->temple_complex_building_id)==4){p=player(c);if(pharaoh_temple_upgrade_present(c->buildings,p->temple_complex_building_id,2)){p=player(c);v=add(p->happiness,10);p->happiness=v>=100?100:v;}}}
    p=player(c);int32_t worst=0;int32_t effects[]={food_effect,labor_effect,tax_effect,wage_effect,housing_effect};
    for(int i=0;i<5;i++)if(effects[i]<worst){worst=effects[i];p->sentiment_low_mood_cause=i+1;}
    if((*c->warning_mode>=2||*c->scenario_mode)&&p->previous_happiness/10!=p->happiness/10&&p->population>300){
        int32_t mood=p->happiness,reason=p->sentiment_low_mood_cause,message=mood<=0?0x69:mood>=100?0x74:mood/10+0x6a,detail=(mood<50&&reason!=0)?add(reason,0x74):0;
        if(message)c->post_warning(c->user,message,0,0);if(detail)c->post_warning(c->user,detail,0,0);
    }
    p=player(c);p->previous_happiness=p->happiness;
}
