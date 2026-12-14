#include "ui/CityTopbar.h"
#include "ui/WindowIds.h"

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static const ScenarioPlayerRuntime *Player(const CityTopbar *c)
{return &c->players[*c->currentPlayer];}

/* Native0051F0A0; reused Unit02349. Keep drawing advance and all cache
 * storage live across the native child boundaries. No previousMonth store
 * appears in the original controller. */
void CityDrawTopbar(CityTopbar *c,int32_t force)
{
    const int32_t font=*c->bodyFont;
    if(*c->editorActive==1 && *c->windowId==WindowCity)
        c->drawText(c->userData,c->scenarioName,260,4,*c->headingFont,0);
    switch(*c->windowId) {
    case WindowFrontMenu:case WindowTimedTransition:case WindowMessageDialog:case WindowAdvisors:case WindowFileDialog:case WindowNumericInput:case WindowSelectList:case WindowMapFileDialog:case WindowMessageList:
    case WindowCityAlternate:case WindowVideo:case WindowWorldMap:case WindowEditorEmpireMap:case WindowCampaignMenu:case WindowTradeRouteOpened:case WindowResourceSettings:case WindowLaborPriority:case WindowFestival:
    case WindowSalary:case WindowDonate:case WindowGift:case WindowPlayerSelection:case WindowMainMenu:case WindowPopup:case WindowSelectListAlt:case WindowVideoPlayer:case WindowBurialProvisions:case WindowSalaryFromInfo:case WindowHoldFestival:return;
    }
    if(*c->windowId>50) return;
    int32_t redraw=Player(c)->population==*c->previousPopulation?force:1;
    if(Player(c)->treasury!=*c->previousTreasury) redraw=1;
    if(*c->month==*c->previousMonth && redraw==0) {
        if(*c->redrawMode<1) return;
        if(*c->redrawMode==1 || *c->redrawMode==2)
            c->drawBackground(c->userData,0,*c->screenWidth);
    } else {
        *c->redrawMode=1;
        c->drawBackground(c->userData,0,*c->screenWidth);
    }
    *c->redrawMode=0;
    *c->previousPopulation=Player(c)->population;
    *c->previousTreasury=Player(c)->treasury;
    if(*c->editorActive==1) {
        c->drawButtons(c->userData,c->editorMenu,4);
        /* Native signed divide-by-five, final result stored as WORD. */
        *c->menuButtonX=(int16_t)((uint32_t)*c->screenWidth-(uint32_t)(*c->screenWidth/5));
        c->drawMenuButton(c->userData);
        return;
    }
    c->drawButtons(c->userData,c->gameMenu,4);
    *c->textAdvance=0;
    const int32_t moneyFont=Player(c)->treasury<0?*c->negativeFont:*c->bodyFont;
    /* cache x positions, treasury label/number, population label/number,
     * month label and year offset differ independently in the native code. */
    static const int32_t positions[3][9]={
        {242,367,485,250,245,375,367,515,504},
        {338,458,652,343,339,470,466,655,655},
        {493,637,885,495,501,645,651,883,883}
    };
    const int32_t width=*c->screenWidth;
    const int32_t row=width==640?0:width==800?1:width==1024?2:-1;
    if(row>=0) {
        const int32_t *p=positions[row];
        *c->treasuryX=p[0];*c->populationX=p[1];*c->dateX=p[2];
        c->drawLanguage(c->userData,6,0,p[3],5,moneyFont,0,*c->originX,*c->originY);
        c->drawNumber(c->userData,Player(c)->treasury,'@',c->spaceText,Add(*c->textAdvance,p[4]),5,
            moneyFont,0,*c->originX,*c->originY);
        *c->textAdvance=0;
        c->drawLanguage(c->userData,6,1,p[5],5,font,65535,*c->originX,*c->originY);
        c->drawNumber(c->userData,Player(c)->population,'@',c->spaceText,Add(*c->textAdvance,p[6]),5,
            font,65535,*c->originX,*c->originY);
        *c->textAdvance=0;
        c->drawLanguage(c->userData,25,*c->month,p[7],5,font,0,*c->originX,*c->originY);
        c->drawYear(c->userData,row==0?2:0,*c->year,Add(*c->textAdvance,p[8]),5,font,0);
    }
    *c->menuButtonX=(int16_t)((uint32_t)*c->dateX-(uint32_t)(*c->screenWidth==640?10:47));
    c->drawMenuButton(c->userData);
}

static void Topbar(void *data,int32_t force)
{CityDrawTopbar(data,force);}
void SidebarBindTopbar(SidebarBackgroundOperations *o,CityTopbar *c)
{o->draw0051f0a0=Topbar;o->topbarUserData=c;}
