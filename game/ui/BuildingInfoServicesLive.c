#include "ui/BuildingInfoServicesLive.h"
#include "core/PercentageScale.h"
#include "core/StaticObjects.h"
#include "runtime/TextLoading.h"
#include <stddef.h>
#include "building/BuildingTypeIds.h"
#include "commerce/ResourceIds.h"

/* Whole current/old BuildingInfoManager service/culture/religion/government
 * C, with the pinned Native field widths and rendering call contracts.
 * The noncontiguous515D10..516010 festival tail belongs to4FC820's body. */
_Static_assert(sizeof(InfoServicesPlayerRecord)==0x49d8,"native player stride");
_Static_assert(offsetof(InfoServicesPlayerRecord,taxPercentage)==0x8&&
    offsetof(InfoServicesPlayerRecord,palaceBuildingId)==0x2790&&
    offsetof(InfoServicesPlayerRecord,stolenThisYear)==0x2c84&&
    offsetof(InfoServicesPlayerRecord,salary)==0x2c98&&
    offsetof(InfoServicesPlayerRecord,salaryRank)==0x2c9c&&
    offsetof(InfoServicesPlayerRecord,monthsSinceFestival)==0x438c&&
    offsetof(InfoServicesPlayerRecord,palacePlaced)==0x4486&&
    offsetof(InfoServicesPlayerRecord,palaceRobberies)==0x448c&&
    offsetof(InfoServicesPlayerRecord,festivalPlannedSize)==0x44f8&&
    offsetof(InfoServicesPlayerRecord,festivalPlannedMonths)==0x44fc&&
    offsetof(InfoServicesPlayerRecord,festivalEffectFirst)==0x4528&&
    offsetof(InfoServicesPlayerRecord,festivalEffectSecond)==0x452c,
    "native service player fields");
_Static_assert(sizeof(BuildingTypeRecord)==264&&
    offsetof(BuildingTypeRecord,buildingType)==0x10&&
    offsetof(BuildingTypeRecord,walkerId)==0x2a&&
    offsetof(BuildingTypeRecord,storageLinkAmount)==0x3c&&
    offsetof(BuildingTypeRecord,numWorkers)==0x40&&
    offsetof(BuildingTypeRecord,runtimeValueA6)==0xa6&&
    offsetof(BuildingTypeRecord,runtimeValueA7)==0xa7&&
    offsetof(BuildingTypeRecord,runtimeValueA8)==0xa8&&
    offsetof(BuildingTypeRecord,templeUpgrade)==0xa9&&
    offsetof(BuildingTypeRecord,moneyValue)==0xb8&&
    offsetof(BuildingTypeRecord,secondaryInputStock)==0xcc,
    "native signed WORD workers/stocks/type and BYTE show-day overlays");

static const StorageInfoDrawContext *Draw(const InfoServicesLiveContext *c)
{ return c->drawing; }
static BuildingInfoLiveContext *Ui(const InfoServicesLiveContext *c)
{ return Draw(c)->ui; }
static const BuildingTypeRecord *Building(const InfoServicesLiveContext *c)
{ return &Ui(c)->buildings[Ui(c)->window->buildingId]; }
static const InfoServicesPlayerRecord *Player(const InfoServicesLiveContext *c)
{ return &c->players[*c->currentPlayer]; }
static int32_t Signed32(uint32_t v)
{ return v<=INT32_MAX?(int32_t)v:(int32_t)(v&INT32_MAX)-INT32_MAX-1; }
static int32_t Add32(int32_t a,int32_t b)
{ return Signed32((uint32_t)a+(uint32_t)b); }
static void Image(const InfoServicesLiveContext *c,int32_t id,int32_t x,int32_t y)
{ (void)ImageDraw(Draw(c)->layout->innerPanel->drawing,id,x,y); }
static void LanguageFont(const InfoServicesLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,const BitmapFont *font,int32_t fontId)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawLanguage(Draw(c)->text,font,group,entry,x,y,fontId,0,w->x,w->y);
}
static void Language(const InfoServicesLiveContext *c,int32_t group,int32_t entry,int32_t x,int32_t y)
{ LanguageFont(c,group,entry,x,y,Draw(c)->fontBlack,*Ui(c)->fontBlack); }
static void Centered(const InfoServicesLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t width,const BitmapFont *font,int32_t fontId)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawCenteredLanguage(Draw(c)->text,font,group,entry,x,y,width,fontId,0,w->x,w->y);
}
static void MultilineFont(const InfoServicesLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t width,const BitmapFont *font,int32_t fontId)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoUiDrawMultiline(Draw(c)->layout,Draw(c)->wrapped,font,group,entry,x,y,width,
        fontId,0,w->x,w->y);
}
static void Multiline(const InfoServicesLiveContext *c,int32_t group,int32_t entry,int32_t y)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    MultilineFont(c,group,entry,w->x+32,y,(w->widthBlocks-4)*16,Draw(c)->fontBlack,*Ui(c)->fontBlack);
}
static void Number(const InfoServicesLiveContext *c,int32_t value,const char *suffix,int32_t x,int32_t y)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawNumber(Draw(c)->text,Draw(c)->fontBlack,value,'@',suffix,x,y,
        *Ui(c)->fontBlack,0,w->x,w->y);
}
static void AmountFont(const InfoServicesLiveContext *c,int32_t entry,int32_t value,
    int32_t x,int32_t y,const BitmapFont *font,int32_t fontId)
{ InfoTextDrawAmount(Draw(c)->text,font,Draw(c)->numberSuffix,8,entry,value,x,y,fontId,0); }
static void TitleAt(const InfoServicesLiveContext *c,int32_t group,int32_t entry,int32_t dy)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    PanelFrameDrawNative(Draw(c)->layout->outerPanel,w->x,w->y,w->widthBlocks,w->heightBlocks);
    Centered(c,group,entry,w->x,w->y+dy,w->widthBlocks*16,Draw(c)->fontTitle,*Ui(c)->fontTitle);
}
static void Start(const InfoServicesLiveContext *c,int32_t help,int32_t group,int32_t entry)
{
    BuildingInfoLiveState *w=Ui(c)->window;w->helpId=help;
    if(w->firstDraw){(void)NativeReturnZero0047d350();w->firstDraw=0;}
    TitleAt(c,group,entry,10);
}
static void Inner(const InfoServicesLiveContext *c,int32_t y,int32_t height)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoLayoutDrawInnerPanel(Draw(c)->layout,w->x+16,w->y+y,w->widthBlocks-2,height,w->x,w->y);
}
static void Workers(const InfoServicesLiveContext *c)
{ Inner(c,136,4);InfoDrawEmployment(Draw(c),Ui(c)->window->y+142); }
static void VenueWorkers(const InfoServicesLiveContext *c,int32_t height)
{ Inner(c,136,height);InfoDrawEmployment(Draw(c),Ui(c)->window->y+138); }
static void NoRoad(const InfoServicesLiveContext *c,int32_t y)
{ Multiline(c,69,25,y); }
static int32_t Staffing(const InfoServicesLiveContext *c,int32_t base)
{
    const int32_t percent=Ui(c)->window->details.workerPercentage;
    return base+(percent>=100?0:percent>=75?1:percent>=50?2:percent>=25?3:4);
}
static void ServiceState(const InfoServicesLiveContext *c,int32_t group,int32_t working)
{
    const int32_t y=Ui(c)->window->y+56;
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,y);
    else Multiline(c,group,Building(c)->numWorkers<1?2:working,y);
}
static void LocalWalkerState(const InfoServicesLiveContext *c,int32_t group)
{
    const int32_t y=Ui(c)->window->y+56;
    if(Ui(c)->window->details.roadAccess<1){NoRoad(c,y);return;}
    if(Building(c)->numWorkers==0){Multiline(c,group,9,y);return;}
    Multiline(c,group,Building(c)->walkerId==0?3:2,y);
    Multiline(c,group,Staffing(c,4),Ui(c)->window->y+72);
}
static void Stock(const InfoServicesLiveContext *c,int32_t resource)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    *Ui(c)->textWidth=0;
    Image(c,Add32(*Ui(c)->resourceImages,resource),w->x+20,w->y+30);
    Number(c,Building(c)->storageLinkAmount,c->spaceSuffix,w->x+40+*Ui(c)->textWidth,w->y+35);
    Language(c,23,resource,w->x+40+*Ui(c)->textWidth,w->y+35);
}
static void Description(const InfoServicesLiveContext *c,int32_t group,int32_t bottom)
{ Multiline(c,group,1,Ui(c)->window->y+Ui(c)->window->heightBlocks*16-bottom); }
static void VenueStock(const InfoServicesLiveContext *c,int32_t resource,int32_t iconX,
    int32_t textX,int32_t group,int32_t text,int32_t amount)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    Image(c,Add32(*Ui(c)->resourceImages,resource),w->x+iconX,w->y+36);
    *Ui(c)->textWidth=0;Language(c,group,text,w->x+textX,w->y+40);
    AmountFont(c,10,amount<1?0:amount,w->x+textX+*Ui(c)->textWidth,w->y+40,
        Draw(c)->fontBlack,*Ui(c)->fontBlack);
}
static void ShowDays(const InfoServicesLiveContext *c,int32_t group,int32_t noShow,
    int32_t daysText,uint8_t days,int32_t dy)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    if(days==0){LanguageFont(c,group,noShow,w->x+32,w->y+dy,Draw(c)->fontGreen,*Ui(c)->fontGreen);return;}
    *Ui(c)->textWidth=0;
    LanguageFont(c,group,daysText,w->x+32,w->y+dy,Draw(c)->fontGreen,*Ui(c)->fontGreen);
    AmountFont(c,44,(int32_t)days*2,w->x+32+*Ui(c)->textWidth,w->y+dy,
        Draw(c)->fontGreen,*Ui(c)->fontGreen);
}

/* 004FC8E0 /004FCC90 /004FCF10 /004FD120 /004FD4B0. */
void InfoServicesDrawBandstand(const InfoServicesLiveContext *c)
{
    Start(c,72,71,0);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,Ui(c)->window->y+56);
    else {
        const BuildingTypeRecord *b=Building(c);int32_t text=-1;
        if(b->numWorkers<1)text=6;else if(b->runtimeValueA6==0)text=2;
        else if(b->runtimeValueA6==2)text=3;else if(b->runtimeValueA8!=0)text=4;
        else if(b->runtimeValueA7!=0)text=5;
        if(text>=0)Multiline(c,71,text,Ui(c)->window->y+56);
    }
    VenueWorkers(c,7);
    ShowDays(c,71,9,10,Building(c)->runtimeValueA7,182);
    ShowDays(c,71,7,8,Building(c)->runtimeValueA8,202);
}
void InfoServicesDrawBooth(const InfoServicesLiveContext *c)
{
    Start(c,71,72,0);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,Ui(c)->window->y+56);
    else {
        const BuildingTypeRecord *b=Building(c);int32_t text=-1;
        if(b->numWorkers<1)text=4;else if(b->runtimeValueA6==0)text=2;
        else if(b->runtimeValueA7!=0)text=3;
        if(text>=0)Multiline(c,72,text,Ui(c)->window->y+56);
    }
    VenueWorkers(c,6);ShowDays(c,72,5,6,Building(c)->runtimeValueA7,182);
}
void InfoServicesDrawSenetHouse(const InfoServicesLiveContext *c)
{
    Start(c,74,73,0);VenueStock(c,Beer,32,60,73,7,Building(c)->storageLinkAmount);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,Ui(c)->window->y+56);
    else if(Building(c)->numWorkers<1)Multiline(c,73,4,Ui(c)->window->y+56);
    VenueWorkers(c,6);
}
void InfoServicesDrawZoo(const InfoServicesLiveContext *c)
{
    Start(c,479,308,0);VenueStock(c,GameMeat,32,60,308,6,Building(c)->storageLinkAmount);
    VenueStock(c,Straw,255,280,308,7,Building(c)->secondaryInputStock);
    const int32_t y=Ui(c)->window->y+72;
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,y);
    else {
        const BuildingTypeRecord *b=Building(c);
        const int32_t text=b->numWorkers<1?4:b->storageLinkAmount<1?2:b->secondaryInputStock<1?3:1;
        Multiline(c,308,text,y);
    }
    VenueWorkers(c,6);
}
void InfoServicesDrawPavilion(const InfoServicesLiveContext *c)
{
    Start(c,73,74,0);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,Ui(c)->window->y+56);
    else {
        const BuildingTypeRecord *b=Building(c);
        const int juggling=b->runtimeValueA7!=0,music=b->runtimeValueA8!=0,dancing=b->templeUpgrade!=0;
        const int shows=juggling+music+dancing;
        const int32_t text=b->numWorkers<1?10:shows==0?2:shows==3?3:
            dancing&&music?4:dancing&&juggling?5:music&&juggling?6:juggling?7:music?8:9;
        Multiline(c,74,text,Ui(c)->window->y+56);
    }
    VenueWorkers(c,6);
    ShowDays(c,74,11,12,Building(c)->runtimeValueA7,182);
    ShowDays(c,74,13,14,Building(c)->runtimeValueA8,197);
    ShowDays(c,74,15,16,Building(c)->templeUpgrade,212);
}
void InfoServicesDrawPerformerSchool(const InfoServicesLiveContext *c,int32_t group)
{
    Start(c,75,group,0);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,Ui(c)->window->y+56);
    else Multiline(c,group,Building(c)->numWorkers<1?7:Staffing(c,2),Ui(c)->window->y+56);
    Workers(c);
}
/* 004FDA00 /004FDC40 /004FDE80. */
void InfoServicesDrawConservatory(const InfoServicesLiveContext *c)
{ InfoServicesDrawPerformerSchool(c,75); }
void InfoServicesDrawDanceSchool(const InfoServicesLiveContext *c)
{ InfoServicesDrawPerformerSchool(c,76); }
void InfoServicesDrawJugglerSchool(const InfoServicesLiveContext *c)
{ InfoServicesDrawPerformerSchool(c,77); }
static void School(const InfoServicesLiveContext *c,int32_t help,int32_t group)
{ Start(c,help,group,0);Stock(c,Papyrus);ServiceState(c,group,3);Workers(c); }
/* 004FF000 /004FF200. */
void InfoServicesDrawScribalSchool(const InfoServicesLiveContext *c)
{ School(c,68,85); }
void InfoServicesDrawLibrary(const InfoServicesLiveContext *c)
{ School(c,70,87); }
static void Service(const InfoServicesLiveContext *c,int32_t help,int32_t group)
{ Start(c,help,group,0);ServiceState(c,group,3);Workers(c); }
/* 004FE9A0 /004FEB00 /004FED40 /004FEEA0. */
void InfoServicesDrawApothecary(const InfoServicesLiveContext *c)
{ Service(c,65,81); }
void InfoServicesDrawMortuary(const InfoServicesLiveContext *c)
{ Start(c,66,82,0);Stock(c,Linen);ServiceState(c,82,Building(c)->storageLinkAmount<1?4:3);Workers(c); }
void InfoServicesDrawPhysician(const InfoServicesLiveContext *c)
{ Service(c,64,83); }
void InfoServicesDrawDentist(const InfoServicesLiveContext *c)
{ Service(c,63,84); }

/* 004FF400 /004FF740 /00504070. 4CC110's temporary selection is restored
 * before either number draw, just as the original police suffix lookups. */
void InfoServicesDrawPoliceStation(const InfoServicesLiveContext *c)
{
    Start(c,86,88,0);LocalWalkerState(c,88);
    TextSelection *selection=Draw(c)->text->selection;const char *saved=selection->current;
    TextSelect(selection,88,10);const char *thefts=selection->current;
    TextSelect(selection,88,11);const char *stolen=selection->current;
    const int32_t theftCount=Player(c)->palaceRobberies;selection->current=saved;
    Number(c,theftCount,thefts,Ui(c)->window->x+32,Ui(c)->window->y+104);
    Number(c,Player(c)->stolenThisYear,stolen,Ui(c)->window->x+32,Ui(c)->window->y+119);
    Workers(c);
}
void InfoServicesDrawFirehouse(const InfoServicesLiveContext *c)
{ Start(c,355,164,0);LocalWalkerState(c,164);Workers(c);Description(c,164,113); }
void InfoServicesDrawArchitectPost(const InfoServicesLiveContext *c)
{ Start(c,81,104,0);LocalWalkerState(c,104);Workers(c); }

static void MoneyIcon(const InfoServicesLiveContext *c)
{ Image(c,Add32(*Ui(c)->resourceImages,21),Ui(c)->window->x+16,Ui(c)->window->y+36); }
static void MoneyKept(const InfoServicesLiveContext *c,int32_t group,int32_t entry,int32_t dx,int32_t dy)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    *Ui(c)->textWidth=0;Language(c,group,entry,w->x+dx,w->y+dy);
    AmountFont(c,0,Signed32(Building(c)->moneyValue),w->x+dx+*Ui(c)->textWidth,w->y+dy,
        Draw(c)->fontBlack,*Ui(c)->fontBlack);
}
static void MoneyAndTax(const InfoServicesLiveContext *c,int32_t group,int32_t dx)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    MoneyKept(c,group,2,dx,43);*Ui(c)->textWidth=0;Language(c,60,1,w->x+260,w->y+43);
    Number(c,Player(c)->taxPercentage,c->percentSuffix,w->x+260+*Ui(c)->textWidth,w->y+43);
    InfoSquareButtonsDraw(c->squareButtons,w->x+226,w->y-37,c->taxArrows,2);
}
/* 00503E10 /00503F00 /00504680 /005048D0 /00504C20. */
void InfoServicesDrawMansionForeground(const InfoServicesLiveContext *c)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoLayoutDrawBorder(Draw(c)->layout,0,w->x+40,w->y+61,400,25,*Ui(c)->focusPrimary==1,w->x,w->y);
    *Ui(c)->textWidth=0;Language(c,103,Add32(Player(c)->salaryRank,3),w->x+44,w->y+65);
    Number(c,Player(c)->salary,c->spaceSuffix,w->x+44+*Ui(c)->textWidth,w->y+65);
    Language(c,103,2,w->x+44+*Ui(c)->textWidth,w->y+65);
}
void InfoServicesDrawMansion(const InfoServicesLiveContext *c)
{ Start(c,78,41,Building(c)->buildingType);MoneyIcon(c);MoneyKept(c,106,2,48,47);Description(c,103,143); }
void InfoServicesDrawPalace(const InfoServicesLiveContext *c)
{
    Start(c,77,41,Building(c)->buildingType);MoneyIcon(c);MoneyAndTax(c,105,32);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,Ui(c)->window->y+56);
    Workers(c);
}
void InfoServicesDrawCourthouse(const InfoServicesLiveContext *c)
{
    Start(c,76,176,0);MoneyKept(c,176,9,32,43);
    const int32_t y=Ui(c)->window->y+63;
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,y);
    else if(Building(c)->numWorkers==0)Multiline(c,176,2,y);
    else {
        Multiline(c,176,Building(c)->walkerId!=0?7:8,y);
        Multiline(c,176,6-Staffing(c,0),Ui(c)->window->y+83);
    }
    Workers(c);Description(c,176,113);
}
void InfoServicesDrawTaxCollector(const InfoServicesLiveContext *c)
{
    Start(c,80,106,0);MoneyIcon(c);MoneyAndTax(c,106,35);
    const BuildingTypeRecord *palace=&Ui(c)->buildings[Player(c)->palaceBuildingId];
    /* MOVSX WORD workers *100 is in[-3276800,3276700], so IDIV cannot
     * reach INT_MIN/-1. Canonical zero-denominator behavior is retained. */
    const PercentageScaleResult percentage=ScaleValueToPercent(
        palace->numWorkers,Draw(c)->models[palace->buildingType].laborers);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,Ui(c)->window->y+56);
    else {
        const int32_t text=Player(c)->palacePlaced==0?11:percentage.value==0?12:
            Building(c)->numWorkers==0?10:Staffing(c,5);
        Multiline(c,106,text,Ui(c)->window->y+72);
    }
    Workers(c);
}

/* 00504300 /005043C0 /00504490 /00504560. */
void InfoServicesDrawMissionPost(const InfoServicesLiveContext *c)
{ Start(c,8,134,0);Multiline(c,134,1,Ui(c)->window->y+106); }
void InfoServicesDrawNativeHut(const InfoServicesLiveContext *c)
{ Start(c,0,131,0);Description(c,131,143); }
void InfoServicesDrawNativeMeeting(const InfoServicesLiveContext *c)
{ Start(c,0,132,0);Description(c,132,143); }
void InfoServicesDrawNativeCrops(const InfoServicesLiveContext *c)
{ Start(c,0,133,0);Description(c,133,143); }

/* 00505460 /00505560. The unsigned switch rejects negative temple god IDs;
 * shrine titles and god images separately use the Native signed min(god,4). */
void InfoServicesDrawOracle(const InfoServicesLiveContext *c)
{
    BuildingInfoLiveState *w=Ui(c)->window;w->helpId=67;
    if(w->firstDraw){(void)NativeReturnZero0047d350();w->firstDraw=0;}
    TitleAt(c,110,0,12);
    Centered(c,13,1,w->x,w->y+w->heightBlocks*16-24,w->widthBlocks*16,Draw(c)->fontBlack,*Ui(c)->fontBlack);
    Description(c,110,143);
}
void InfoServicesDrawTemple(const InfoServicesLiveContext *c,int32_t god)
{
    BuildingInfoLiveState *w=Ui(c)->window;
    const int32_t type=Building(c)->buildingType;
    const int shrine=type>=140&&type<=ShrineGod9;
    const int32_t group=shrine?161:92+((uint32_t)god<=3?(int32_t)god:4);
    if(w->firstDraw){(void)NativeReturnZero0047d350();w->firstDraw=0;}
    w->helpId=67;
    const int32_t shownGod=god<4?god:4;
    const int32_t drawType=Building(c)->buildingType;
    const int drawShrine=drawType>=140&&drawType<=ShrineGod9;
    TitleAt(c,group,drawShrine?Add32(shownGod,shownGod):0,12);
    const int32_t panelBlocks=shrine?0:4;
    if(panelBlocks){Inner(c,56,panelBlocks);InfoDrawEmployment(Draw(c),w->y+62);}
    if(w->details.roadAccess>0)
        Image(c,Add32(Add32(*Ui(c)->panelButtonImages,21),shownGod),w->x+190,(w->heightBlocks+panelBlocks)*16+w->y-182);
    else NoRoad(c,(w->heightBlocks-8)*16+w->y);
}

static int32_t UnplannedFestival(const InfoServicesLiveContext *c)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    if(Player(c)->festivalEffectFirst==0||Player(c)->festivalEffectSecond==0){
        Centered(c,58,16,w->x+82,w->y+154,300,Draw(c)->fontWhite,*Ui(c)->fontWhite);
        const int32_t m=Player(c)->monthsSinceFestival;
        return m<2?0:m<7?1:m<13?2:m<19?3:m<25?4:m<31?5:6;
    }
    Centered(c,58,52,w->x+82,w->y+154,300,Draw(c)->fontWhite,*Ui(c)->fontWhite);
    const int32_t m=Player(c)->monthsSinceFestival;return m<2?7:m<7?8:9;
}
static int32_t PlannedFestival(const InfoServicesLiveContext *c,int32_t size)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    const int32_t orderedMonths=size==1?2:size==2?3:4;
    const int32_t oneMonthText=size==1?10:size==2?20:31;
    *Ui(c)->textWidth=0;
    LanguageFont(c,58,Player(c)->festivalPlannedMonths>orderedMonths?53:34,w->x+102,w->y+154,
        Draw(c)->fontWhite,*Ui(c)->fontWhite);
    const int32_t months=Player(c)->festivalPlannedMonths;
    if(months==1)LanguageFont(c,58,54,w->x+102+*Ui(c)->textWidth,w->y+154,Draw(c)->fontWhite,*Ui(c)->fontWhite);
    else LanguageFont(c,160,Add32(months,*c->month)%12,w->x+102+*Ui(c)->textWidth,w->y+154,
        Draw(c)->fontWhite,*Ui(c)->fontWhite);
    return Add32(oneMonthText-1,months);
}
/* Whole004FC820 including its existing515D10..516010 shared tail; no
 * additional Native owner is claimed for these private C helpers. */
void InfoServicesDrawFestivalSquare(const InfoServicesLiveContext *c)
{
    Start(c,366,188,0);Multiline(c,188,1,Ui(c)->window->y+55);
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoLayoutDrawInnerPanel(Draw(c)->layout,w->x+40,w->y+118,w->widthBlocks-5,6,w->x,w->y);
    *Ui(c)->textWidth=0;
    AmountFont(c,4,Player(c)->monthsSinceFestival,w->x+112,w->y+130,Draw(c)->fontWhite,*Ui(c)->fontWhite);
    LanguageFont(c,58,15,w->x+112+*Ui(c)->textWidth,w->y+130,Draw(c)->fontWhite,*Ui(c)->fontWhite);
    const int32_t size=Player(c)->festivalPlannedSize;
    const int32_t text=size==0?UnplannedFestival(c):PlannedFestival(c,size);
    MultilineFont(c,295,text,w->x+56,w->y+175,380,Draw(c)->fontWhite,*Ui(c)->fontWhite);
}
