#include "pharaoh/ui/advisor_hint_live.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/events/event_queries.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t scale100(int32_t a){return (int32_t)((uint32_t)a*100u);}
static PharaohScenarioPlayerRuntime *player(const PharaohAdvisorHintLive*c){return (PharaohScenarioPlayerRuntime *)(void *)c->players+*c->current_player;}
static int32_t x(const PharaohAdvisorHintLive*c,int32_t delta){return add(*c->g.panel_x,delta);}
static int32_t y(const PharaohAdvisorHintLive*c,int32_t delta){return add(*c->g.panel_y,delta);}
void pharaoh_advisor_hint_draw_live(const PharaohAdvisorHintLive*c){
    int32_t entry=-1,button=0;PharaohScenarioPlayerRuntime*p=player(c);
    switch(*c->button_parameter){
    case 0:{int32_t v=p->sentiment_low_mood_cause;switch(v){case 1:case 5:button=7;break;case 2:case 4:button=1;break;case 3:button=12;break;default:break;}
        if(p->happiness<50)entry=add(v,0x25);else if(p->happiness<100){entry=0x2a;button=0;}break;}
    case 1:{entry=p->no_immigration_cause;if(entry==0||entry==1)button=1;else if(entry==2||entry==3)button=7;
        int32_t mode=p->migration_state;if(mode==1){
            if(add(p->kingdom_soldiers_present,p->enemy_presence_ticks)>3)entry=-1;
            else if(p->migration_newcomers>=5){entry=0x44;button=0;}
            else if(p->refused_immigrants_today!=0||p->room_in_houses<=0){entry=0x3c;button=7;}
            else if(p->migration_percentage>=80){entry=0x44;button=0;}
            else entry=add(entry,0x3d);
        }else if(mode==0){if(p->refused_immigrants_today==0&&p->room_in_houses>0)entry=add(entry,0x46);else{entry=0x45;button=7;}}
        else{entry=0x43;button=0;}break;}
    case 2:{int32_t a=p->unemployment_rate,b=p->labor_unfilled;button=1;
        if(a>=18)entry=0x55;else if(a>=11)entry=0x56;else if(a>=6)entry=0x57;else if(a>0)entry=0x58;
        else if(b>=21)entry=0x59;else if(b>=11)entry=0x5a;else if(b>=6)entry=0x5b;else if(b>0)entry=0x5c;
        if(a<6&&b<6)entry=0x5d;break;}
    case 3:button=7;if((int32_t)p->food_months<=0)entry=99;else if(scale100((int32_t)p->food_stored_total)/p->food_monthly_need<50)entry=100;else entry=102;break;
    case 4:{button=7;entry=0xd4;if(p->population!=0){int32_t v=c->food_supply(c->user);p=player(c);v=scale100(v)/p->population;
        entry=v>150?0xd9:v>110?0xd8:v>95?0xd7:v>85?0xd6:v>70?0xd5:0xd4;}break;}
    case 5:button=8;entry=add(p->health_rating/10,0x72);break;
    case 6:{button=11;int low=0,high=0,minimum=100;
        for(int i=0;i<5;i++){int v=p->god_moods[i];if(v<40)++low;if(v<minimum)minimum=v;}
        for(int i=0;i<5;i++)if(p->god_moods[i]>60)++high;
        if(low==0){if(high<=2)entry=0x92+high;}else entry=(low>=4?0x8a:0x92-2*low)+(minimum<20);break;}
    case 7:{button=12;int32_t n=add((int32_t)p->taxes_uncollected[1],(int32_t)p->taxes_uncollected[0]);if(n&&add((int32_t)p->taxes_collected[1],(int32_t)p->taxes_collected[0])/n<1)entry=0x9b;
        else entry=p->treasury>p->treasury_copy?0x9c:0x9d+(p->treasury<p->treasury_copy);break;}
    case 8:{button=12;int32_t v=p->crime_level;entry=v>=10?0xa5:v==0?0xa9:v<2?0xa8:0xa6+(v<5);break;}
    case 9:{int enabled=0,status5=0,status67=0;for(const uint8_t*r=c->next_request(c->user,0);r;r=c->next_request(c->user,r)){
        const PharaohScenarioEvent*e=(const PharaohScenarioEvent*)(const void*)r;if((uint16_t)e->item_runtime_value!=PHARAOH_RESOURCE_TROOPS)continue;if(c->request_enabled(c->user,r))enabled=1;uint16_t s=(uint16_t)e->state;if(s==5)status5=1;if(s==6||s==7)status67=1;}
        p=player(c);button=2;if(p->kingdom_soldiers_present!=0)entry=0xb5;else if(p->enemy_presence_ticks!=0)entry=0xb4;
        else if(c->invasion_running(c->user))entry=0xb3;else if(status67||status5)entry=0xb7;else if(enabled)entry=0xb6;else{p=player(c);entry=0xb1+(p->soldiers>=0);}break;}
    case 10:{int count=0;for(const uint8_t*r=c->next_request(c->user,0);r;r=c->next_request(c->user,r)){
        if(c->request_enabled(c->user,r)){if(count>=5)break;if(((const PharaohScenarioEvent*)(const void*)r)->item_runtime_value)++count;}}
        button=4;entry=count==0?0xbf:count<3?0xbe:0xbc+(count<5);break;}
    case 11:button=7;entry=add(add(c->flood_quality(c->user),19)/20,0xc6);break;
    default:break;
    }
    player(c)->advice_advisor=button;
    if(entry<0)return;
    const PharaohWindowDrawOperations*d=c->draw;
    d->grey_rect(d->user_data,x(c,32),y(c,60),576,272,0);
    d->panel(d->user_data,x(c,16),y(c,144),38,11);
    c->multiline(c->user,61,entry,x(c,32),y(c,160),612,c->g.fonts[0],0,*c->g.origin_x,*c->g.origin_y);
    d->centered(d->user_data,13,1,x(c,16),y(c,296),608,c->g.fonts[0],0,*c->g.origin_x,*c->g.origin_y);
    if(c->button_visible[button])d->image_buttons(d->user_data,x(c,32),y(c,272),c->buttons[button],1);
}
#undef P
