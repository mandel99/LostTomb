#include "pharaoh/scenario/mission_outcome_live.h"
#include "pharaoh/ui/window_ids.h"
#include <stddef.h>
#include <string.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/ui/message_ids.h"
static PharaohScenarioPlayerRuntime *player(const PharaohMissionOutcomeLive *c){return (PharaohScenarioPlayerRuntime *)(void *)c->players+*c->current_player;}
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
/* 004EA2C0 */
void pharaoh_mission_evaluate_outcome_live(const PharaohMissionOutcomeLive *c){
    *c->population_failure=0;
    if(*c->disabled)return;
    *c->outcome=1;
    PharaohScenarioPlayerRuntime *p=player(c);
    int32_t goals=0;
    if(c->rating_enabled[0]){++goals;if(p->culture_rating<c->rating_threshold[0])*c->outcome=0;}
    if(c->rating_enabled[1]){++goals;if(p->prosperity_rating<c->rating_threshold[1])*c->outcome=0;}
    if(*c->population_enabled){++goals;if(p->population<*c->population_threshold)*c->outcome=0;}
    if(c->rating_enabled[2]){
        ++goals;
        if(p->monument_rating<c->rating_threshold[2])*c->outcome=0;
        if(!c->resources_complete(c->user))*c->outcome=0;
        for(int32_t i=0;i<3;++i)c->check_slot(c->user,i);
        p=player(c);
    }
    if(c->rating_enabled[3]){++goals;if(p->kingdom_rating<c->rating_threshold[3])*c->outcome=0;}
    if(*c->building_count){
        ++goals;int32_t n=LevelMapGetHouseCountForLevel(c->buildings,*c->building_kind);
        if(n<*c->building_count)*c->outcome=0;
        p=player(c);
    }
    if(!*c->advisor_override && *c->mission_id==*c->tutorial_mission && !*c->tutorial_completed && *c->tutorial_required){
        if(LevelMapGetHouseCountForLevel(c->buildings,9)>0)pharaoh_tutorial_set_flag(c->tutorial,11);
        p=player(c);
    }
    int32_t survival=*c->survival_mode, deadline=*c->deadline_mode;
    bool skip_date=false;
    if(goals==0){*c->outcome=0;if(survival)++goals;if(deadline)++goals;}
    else if(*c->outcome==1 && !deadline)skip_date=true;
    if(!skip_date){
        int32_t year=*c->deadline_year;
        if(survival){int32_t phase=p->difficulty;if(phase==0)year=add(year,7);else if(phase==1)year=add(year,2);}
        if(*c->year<year){if(deadline)*c->outcome=0;}
        else if(survival || (deadline && *c->outcome==0))*c->outcome=-1;
    }
    int32_t losses=add(p->kingdom_soldiers_present,p->enemy_presence_ticks);
    if(losses>add(p->soldiers,2) && p->population<p->highest_population/4){*c->outcome=-1;*c->population_failure=1;}
    if(losses>0 && p->population<=0){*c->outcome=-1;*c->population_failure=1;}
    if(*c->suppress_outcome==1)*c->outcome=0;
    if(!goals)*c->outcome=0;
    if(p->countdown_active)*c->outcome=(int8_t)(p->countdown_value<=0);
    if(*c->force_win)*c->outcome=1;
    else if(!*c->outcome)return;
    int8_t result=*c->outcome;
    *c->construction_tool=0;*c->game_speed_flag=0;
    if(result<1){
        if(!p->mission_lost_message_shown && (*c->population_failure || !survival || p->difficulty<=0)){
            p->mission_lost_message_shown=1;*c->popup=1;
            pharaoh_city_message_post(c->messages,MessageDefeat,0,0,0,0);
        }else{
            c->lose_prepare(c->user);c->timed_transition(c->user,1,WindowMissionEnd,1000);
        }
        *c->force_win=0;return;
    }
    /* 0051F780 is a single RET; no observable action. */
    p=player(c);
    if(!p->mission_won_window_shown){
        p->mission_won_window_shown=1;*c->popup=1;*c->window_id=WindowMissionWon;*c->redraw=1;return;
    }
    *c->video_flag_a=0;*c->video_flag_b=0;*c->video_flag_c=0;*c->video_mode=2;
    c->clear_video(c->user);
    if(*c->mission_id>=10 && !*c->advisor_override){
        c->start_video(c->user,"smk\\win_game.smk",sub(*c->screen_width,400)/2,sub(*c->screen_height,292)/2,1,0x42);
        *c->force_win=0;return;
    }
    const char *path=*c->victory_alternate?"smk\\victory_senate.smk":"smk\\victory_balcony.smk";
    c->start_video(c->user,path,sub(*c->screen_width,400)/2,sub(*c->screen_height,292)/2,1,0x42);
    int32_t toggle=!*c->victory_alternate;
    *c->force_win=0;*c->victory_alternate=toggle;
}
