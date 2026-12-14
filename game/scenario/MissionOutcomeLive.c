#include "scenario/MissionOutcomeLive.h"
#include "ui/WindowIds.h"
#include <stddef.h>
#include <string.h>
#include "scenario/PlayerRecord.h"
#include "ui/MessageIds.h"
#include "building/BuildingTypeIds.h"
static ScenarioPlayerRuntime *Player(const MissionOutcomeLive *c){return (ScenarioPlayerRuntime *)(void *)c->players+*c->currentPlayer;}
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
/* 004EA2C0 */
void MissionEvaluateOutcomeLive(const MissionOutcomeLive *c){
    *c->populationFailure=0;
    if(*c->disabled)return;
    *c->outcome=1;
    ScenarioPlayerRuntime *p=Player(c);
    int32_t goals=0;
    if(c->ratingEnabled[0]){++goals;if(p->cultureRating<c->ratingThreshold[0])*c->outcome=0;}
    if(c->ratingEnabled[1]){++goals;if(p->prosperityRating<c->ratingThreshold[1])*c->outcome=0;}
    if(*c->populationEnabled){++goals;if(p->population<*c->populationThreshold)*c->outcome=0;}
    if(c->ratingEnabled[2]){
        ++goals;
        if(p->monumentRating<c->ratingThreshold[2])*c->outcome=0;
        if(!c->resourcesComplete(c->user))*c->outcome=0;
        for(int32_t i=0;i<3;++i)c->checkSlot(c->user,i);
        p=Player(c);
    }
    if(c->ratingEnabled[3]){++goals;if(p->kingdomRating<c->ratingThreshold[3])*c->outcome=0;}
    if(*c->buildingCount){
        ++goals;int32_t n=LevelMapGetHouseCountForLevel(c->buildings,*c->buildingKind);
        if(n<*c->buildingCount)*c->outcome=0;
        p=Player(c);
    }
    if(!*c->advisorOverride && *c->missionId==*c->tutorialMission && !*c->tutorialCompleted && *c->tutorialRequired){
        if(LevelMapGetHouseCountForLevel(c->buildings,9)>0)TutorialSetFlag(c->tutorial,11);
        p=Player(c);
    }
    int32_t survival=*c->survivalMode, deadline=*c->deadlineMode;
    bool skipDate=false;
    if(goals==0){*c->outcome=0;if(survival)++goals;if(deadline)++goals;}
    else if(*c->outcome==1 && !deadline)skipDate=true;
    if(!skipDate){
        int32_t year=*c->deadlineYear;
        if(survival){int32_t phase=p->difficulty;if(phase==0)year=Add(year,7);else if(phase==1)year=Add(year,2);}
        if(*c->year<year){if(deadline)*c->outcome=0;}
        else if(survival || (deadline && *c->outcome==0))*c->outcome=-1;
    }
    int32_t losses=Add(p->kingdomSoldiersPresent,p->enemyPresenceTicks);
    if(losses>Add(p->soldiers,2) && p->population<p->highestPopulation/4){*c->outcome=-1;*c->populationFailure=1;}
    if(losses>0 && p->population<=0){*c->outcome=-1;*c->populationFailure=1;}
    if(*c->suppressOutcome==1)*c->outcome=0;
    if(!goals)*c->outcome=0;
    if(p->countdownActive)*c->outcome=(int8_t)(p->countdownValue<=0);
    if(*c->forceWin)*c->outcome=1;
    else if(!*c->outcome)return;
    int8_t result=*c->outcome;
    *c->constructionTool=BuildingNone;*c->gameSpeedFlag=0;
    if(result<1){
        if(!p->missionLostMessageShown && (*c->populationFailure || !survival || p->difficulty<=0)){
            p->missionLostMessageShown=1;*c->popup=1;
            CityMessagePost(c->messages,MessageDefeat,0,0,0,0);
        }else{
            c->losePrepare(c->user);c->timedTransition(c->user,1,WindowMissionEnd,1000);
        }
        *c->forceWin=0;return;
    }
    /* 0051F780 is a single RET; no observable action. */
    p=Player(c);
    if(!p->missionWonWindowShown){
        p->missionWonWindowShown=1;*c->popup=1;*c->windowId=WindowMissionWon;*c->redraw=1;return;
    }
    *c->videoFlagA=0;*c->videoFlagB=0;*c->videoFlagC=0;*c->videoMode=2;
    c->clearVideo(c->user);
    if(*c->missionId>=10 && !*c->advisorOverride){
        c->startVideo(c->user,"smk\\win_game.smk",Sub(*c->screenWidth,400)/2,Sub(*c->screenHeight,292)/2,1,0x42);
        *c->forceWin=0;return;
    }
    const char *path=*c->victoryAlternate?"smk\\victory_senate.smk":"smk\\victory_balcony.smk";
    c->startVideo(c->user,path,Sub(*c->screenWidth,400)/2,Sub(*c->screenHeight,292)/2,1,0x42);
    int32_t toggle=!*c->victoryAlternate;
    *c->forceWin=0;*c->victoryAlternate=toggle;
}
