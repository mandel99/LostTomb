#include "pharaoh/ui/health_religion_advisors_live.h"
#include "pharaoh/core/percentage_adjust.h"
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static const PharaohScenarioPlayerRuntime *player(const PharaohHealthReligionAdvisorLive*c){return &c->players[*c->current_player];}
static int32_t px(const PharaohHealthReligionAdvisorLive*c,int32_t v){return add(*c->g.panel_x,v);}
static int32_t py(const PharaohHealthReligionAdvisorLive*c,int32_t v){return add(*c->g.panel_y,v);}
static int32_t font(const PharaohHealthReligionAdvisorLive*c,int32_t i){return c->g.fonts[i];}
static void label(const PharaohHealthReligionAdvisorLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t f){const PharaohWindowDrawOperations*d=c->draw;d->text(d->user_data,g,e,px(c,x),py(c,y),font(c,f),0,*c->g.origin_x,*c->g.origin_y);}
static void center(const PharaohHealthReligionAdvisorLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,int32_t f){const PharaohWindowDrawOperations*d=c->draw;d->centered(d->user_data,g,e,px(c,x),py(c,y),w,font(c,f),0,*c->g.origin_x,*c->g.origin_y);}
static void num(const PharaohHealthReligionAdvisorLive*c,int32_t n,int32_t x,int32_t y,int32_t w,int32_t f){c->number_centered(c->user,n,'@',c->suffix,px(c,x),py(c,y),w,font(c,f),0);}
static void multiline(const PharaohHealthReligionAdvisorLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t f){c->multiline(c->user,g,e,px(c,x),py(c,y),512,font(c,f),0,*c->g.origin_x,*c->g.origin_y);}
static int begin(const PharaohHealthReligionAdvisorLive*c,int32_t h,int32_t icon,int32_t g,int repeat){
    const PharaohWindowDrawOperations*d=c->draw;int32_t x=*c->g.origin_x,y=*c->g.origin_y,step=(int32_t)(5u-(uint32_t)*c->g.open_ticks);
    *c->g.panel_x=x;*c->g.panel_y=y;*c->g.panel_width=40;*c->g.panel_height=h;
    if(step>=5){if(repeat){*c->g.panel_height=h;*c->g.panel_width=40;*c->g.panel_y=*c->g.origin_y;*c->g.panel_x=*c->g.origin_x;}return 0;}
    if(step>0){d->rect(d->user_data,add(x,step*16),add(y,step*8),(40-2*step)*16,(h-2*step)*16,0);return 0;}
    d->panel(d->user_data,x,y,40,h);d->sprite(d->user_data,add(*c->image_base,icon),px(c,10),py(c,10));label(c,g,0,60,12,10);return 1;
}
void pharaoh_advisor_health_draw_live(const PharaohHealthReligionAdvisorLive*c){
    const PharaohWindowDrawOperations*d=c->draw;
    if(!begin(c,22,6,56,0))return;
    const PharaohScenarioPlayerRuntime*p=player(c);int32_t entry=p->population<200?16:add(p->health_rating/10,17);
    multiline(c,56,entry,60,46,0);
    label(c,56,3,180,94,0);label(c,56,4,290,94,0);label(c,56,5,478,94,0);
    d->inner_panel(d->user_data,px(c,32),py(c,108),36,4,*c->g.origin_x,*c->g.origin_y);
    static const int32_t rows[3][3]={{206,39,10},{49,40,8},{47,42,11}};
    for(int32_t i=0;i<3;++i){
        int32_t y=112+i*20,idx=rows[i][2];
        label(c,56,rows[i][1],40,y,4);num(c,c->service_counts[rows[i][0]],150,y,100,4);
        int32_t cv=c->coverage[idx];*c->g.text_width=0;
        int32_t pop=cv?player(c)->population:0;
        /* Native prepares all draw arguments before calling percentage helper. */
        int32_t x=px(c,280),yy=py(c,y),f=font(c,4),ox=*c->g.origin_x,oy=*c->g.origin_y;
        int32_t amount=(cv&&pop)?pharaoh_adjust_by_percentage(pop,cv):0;
        d->number(d->user_data,amount,'@',c->suffix,x,yy,f,0,ox,oy);
        label(c,56,6,add(280,*c->g.text_width),y,4);
        cv=c->coverage[idx];entry=cv==0?2:cv>=100?53:add(cv/10,43);
        center(c,56,entry,420,y,200,4);
    }
    *c->g.text_width=0;*c->text_height=0;
    num(c,c->service_counts[46],60,194,5,0); /* 7057F4 */
    multiline(c,56,59,add(57,*c->g.text_width),194,0);
    *c->g.text_width=0;int32_t n=player(c)->plague_house_count;
    entry=n==0?54:n<3?55:n<6?56:n>8?58:57;
    int32_t h=*c->text_height;
    multiline(c,56,entry,60,add(194,h),0);
    *c->text_height=h;
    multiline(c,56,60,add(57,*c->g.text_width),add(194,h),0);
    *c->g.text_width=0;
    num(c,(int32_t)player(c)->food_types_available,60,250,5,0);
    multiline(c,56,61,add(57,*c->g.text_width),250,0);
    p=player(c);switch(p->health_demand){
    case 1:entry=7+(p->houses_requiring_courthouse!=0);break;
    case 2:entry=9+(p->houses_requiring_dentist!=0);break;
    case 3:entry=11+(p->houses_requiring_health!=0);break;
    case 4:entry=13+(p->houses_requiring_more_courthouse!=0);break;
    default:entry=15;break;}
    multiline(c,56,entry,60,275,0);
}
#include "pharaoh/religion/building_types.h"
static void god_count(const PharaohHealthReligionAdvisorLive*c,int32_t i,PharaohGodBuildingKind kind,int32_t x,int32_t y){
    int32_t xx=px(c,x),yy=py(c,y),f=font(c,4);
    int32_t type=pharaoh_religion_building_type_for_god(i,kind);
    c->number_centered(c->user,c->building_counts[type],'@',c->suffix,xx,yy,50,f,0);
}
void pharaoh_advisor_religion_draw_live(const PharaohHealthReligionAdvisorLive*c){
    const PharaohWindowDrawOperations*d=c->draw;
    if(!begin(c,27,9,59,0))return;
    center(c,59,5,180,32,65,0);label(c,28,150,325,46,0);label(c,59,1,255,46,0);
    center(c,59,2,180,46,65,0);label(c,59,3,490,46,0);
    *c->g.text_width=0;
    center(c,59,6,390,18,65,0);center(c,59,8,390,32,65,0);center(c,59,7,390,46,65,0);
    d->inner_panel(d->user_data,px(c,32),py(c,60),36,13,*c->g.origin_x,*c->g.origin_y);
    *c->religion_mode=0;
    for(int32_t i=0;i<5;++i){
        int32_t row=i*40,y=66+row;
        d->text_rect(d->user_data,157,i,(const int16_t *)(const void *)(c->god_buttons+28*i),font(c,4),0,0,0,*c->g.origin_x,*c->g.origin_y);
        if(!*c->religion_mode){
            label(c,187,c->god_enabled[i],100,67+row,4);label(c,158,i,40,87+row,2);
            if(c->god_enabled[i]){
                god_count(c,i,PHARAOH_GOD_BUILDING_TEMPLE,260,y);
                god_count(c,i,PHARAOH_GOD_BUILDING_SHRINE,330,y);
                num(c,player(c)->god_months_since_festival[i],390,y,50,4);
                *c->g.text_width=0;
                label(c,59,player(c)->god_displayed_moods[i]/10+20,450,y,4);
                for(int32_t j=0;j<player(c)->god_wrath_bolts[i]/10;++j)
                    d->sprite(d->user_data,*c->wrath_bolt_image,px(c,add(450+j*10,*c->g.text_width)),py(c,row+62));
                for(int32_t j=0;j<player(c)->god_happy_ankhs[i]/10;++j)
                    d->sprite(d->user_data,*c->happy_ankh_image,px(c,add(450+j*10,*c->g.text_width)),py(c,row+62));
            }else{
                center(c,59,37,260,y,50,4);center(c,59,37,330,y,50,4);center(c,59,37,390,y,50,4);center(c,59,37,460,y,50,4);
            }
            if(c->temple_enabled[i]==1)god_count(c,i,PHARAOH_GOD_BUILDING_TEMPLE_COMPLEX,200,y);
            else center(c,59,37,200,y,50,4);
        }else{
            num(c,player(c)->god_wrath_bolts[i],210,y,50,4);
            num(c,player(c)->god_happy_ankhs[i],245,y,50,4);
            num(c,player(c)->god_moods[i],310,y,50,4);
            num(c,player(c)->god_displayed_moods[i],360,y,50,4);
        }
    }
    c->select_angriest(c->user);
    const PharaohScenarioPlayerRuntime*p=player(c);int32_t god=p->angriest_god,entry;
    if(god>0&&p->god_wrath_bolts[god-1]>4)entry=add(god,14);
    else{int32_t state=p->religion_demand,flag=p->houses_requiring_religion;
        if(state==1)entry=9+(flag!=0);else if(state==2)entry=11;else if(state==3)entry=12;else entry=flag?add(god,14):13;
    }
    multiline(c,59,entry,60,272,0);c->religion_footer(c->user);
}
