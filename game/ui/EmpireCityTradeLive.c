#include "ui/EmpireCityTradeLive.h"
#include "ui/EmpireHitTesting.h"
#include "core/StaticObjects.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "commerce/EmpireQueries.h"

_Static_assert(sizeof(EmpireCityRecord)==0x6a &&
    offsetof(EmpireCityRecord,kind)==2 &&
    offsetof(EmpireCityRecord,routeId)==4 &&
    offsetof(EmpireCityRecord,isOpen)==5 &&
    offsetof(EmpireCityRecord,costToOpen)==0x4e,"native empire city");
_Static_assert(sizeof(EmpireTradeAmounts)==0x90 &&
    sizeof(EmpireRouteRecord)==0x144 &&
    offsetof(EmpireRouteRecord,kind)==0x140,"native trade tables");

static int32_t Add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t Mul100(int32_t a) { return (int32_t)((uint32_t)a*100u); }
static const EmpireCityRecord *City(const EmpireCityTradeLive *c)
{ return &c->cities[*c->selectedCity]; }
static const ScenarioPlayerRuntime *RaFields(const EmpireCityTradeLive *c)
{ return (const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer; }
static int32_t AdjustedLimit(const EmpireCityTradeLive *c,int32_t r)
{
    const ScenarioPlayerRuntime *ra=RaFields(c);
    return GodsRaAdjustValue(c->limits[City(c)->routeId].resource[r],
        ra->raTradeBonusMonths,ra->raTradePenaltyMonths,ra->raTradeMinorPenaltyMonths);
}
static bool HasLimit(const EmpireCityTradeLive *c,int32_t r)
{
    const ScenarioPlayerRuntime *ra=RaFields(c);
    return EmpireCityHasTradeLimit(c->cities,c->limits,*c->selectedCity,r,
        ra->raTradeBonusMonths,ra->raTradePenaltyMonths,ra->raTradeMinorPenaltyMonths);
}
static bool Shown(const EmpireCityTradeLive *c,int32_t object,int32_t r,bool buying)
{
    uint32_t v=buying?EmpireObjectCityBuysResource(c->objects,object,(uint32_t)r):
        EmpireObjectCitySellsResource(c->objects,object,(uint32_t)r);
    return v!=0 && HasLimit(c,r);
}
static bool SoldAndBought(const EmpireCityTradeLive *c,int32_t object,int32_t r)
{
    const ScenarioPlayerRuntime *ra=RaFields(c);
    EmpireTradeTooltipView view={0};
    view.objects=c->objects; view.cities=c->cities; view.routeLimits=c->limits;
    view.selectedObject=*c->selectedObject; view.selectedCity=*c->selectedCity;
    view.raBonus=ra->raTradeBonusMonths; view.raPenalty=ra->raTradePenaltyMonths;
    view.raMinorPenalty=ra->raTradeMinorPenaltyMonths; view.textWidth=c->textWidth;
    return EmpireObjectResourceSoldAndBought(&view,object,r)!=0;
}
static void Text(const EmpireCityTradeLive *c,int32_t entry,int32_t x,int32_t y,bool small)
{
    c->draw->text(c->draw->userData,47,entry,x,y,small?*c->fontSmall:*c->fontBlack,
        0,*c->originX,*c->originY);
}
static void Number(const EmpireCityTradeLive *c,int32_t value,int32_t x,int32_t y)
{
    c->draw->number(c->draw->userData,value,'@',c->numberSuffix,x,y,*c->fontSmall,
        0,*c->originX,*c->originY);
}
static void Image(const EmpireCityTradeLive *c,int32_t id,int32_t x,int32_t y)
{ c->draw->image(c->draw->userData,id,x,y); }
static void Inset(const EmpireCityTradeLive *c,int32_t x,int32_t y)
{ c->draw->inset(c->draw->userData,x,y,19,17); }
static void DrawArrow(const EmpireCityTradeLive *c,int32_t limit,int32_t x,int32_t y)
{
    if(limit>0) Image(c,Add(*c->arrowImages,limit>25?2:limit>15?1:0),x,y);
}
/* Both native selector tables (52E5F0 / 52E604) agree. Zero chooses
 * unscaled, one chooses the secondary resource checks. Resource 36 is
 * explicitly unscaled in the native fallback but the loop ends at 35. */
static bool Scaled(int32_t r)
{
    switch(r) {
        case 10: case 24: case 25: case 26: case 28: case 30: case 35: case 36:
            return false;
        default: return true;
    }
}
static void ClosedRow(const EmpireCityTradeLive *c,int32_t object,
    int32_t x,int32_t y,bool buying)
{
    Text(c,buying?4:5,Add(x,50),Add(y,buying?53:33),false);
    *c->textWidth=0;
    for(int32_t r=1;r<36;++r) {
        if(!Shown(c,object,r,buying)) continue;
        int32_t limit=AdjustedLimit(c,r);
        int32_t row=Add(y,buying?50:28);
        int32_t iconY=Add(row,buying?0:1);
        Inset(c,Add(Add(x,100),*c->textWidth),row);
        Image(c,Add(*c->resourceImages,r),Add(Add(x,101),*c->textWidth),iconY);
        DrawArrow(c,limit,Add(Add(x,113),*c->textWidth),iconY);
        *c->textWidth=Add(*c->textWidth,32);
    }
}
static void OpenRow(const EmpireCityTradeLive *c,int32_t object,
    int32_t x,int32_t y,bool buying)
{
    Text(c,buying?10:11,Add(x,buying?380:30),y,false);
    int32_t column=0,rowY=Add(y,15);
    for(int32_t r=1;r<36;++r) {
        if(!Shown(c,object,r,buying)) continue;
        int32_t cx=Add(x,column*135+(buying?280:0));
        int32_t limit=AdjustedLimit(c,r);
        Inset(c,cx,Add(rowY,buying?0:1));
        Image(c,Add(*c->resourceImages,r),Add(cx,1),Add(rowY,buying?1:2));
        DrawArrow(c,limit,Add(cx,13),rowY);
        /* Native re-reads city/route after the image callbacks. */
        int32_t traded=c->traded[City(c)->routeId].resource[r];
        if(traded>limit) limit=traded;
        if(Scaled(r)) { traded=Mul100(traded); limit=Mul100(limit); }
        if(buying || !SoldAndBought(c,object,r)) {
            *c->textWidth=0;
            int32_t ny=Add(rowY,8);
            Number(c,traded,Add(cx,18),ny);
            Text(c,12,Add(Add(cx,16),*c->textWidth),ny,true);
            Number(c,limit,Add(Add(cx,10),*c->textWidth),ny);
        }
        if(++column==2) { column=0; rowY=Add(rowY,20); }
    }
}
void EmpireWindowDrawCityTradeLive(const EmpireCityTradeLive *c)
{
    int32_t object=Add(*c->selectedObject,-1);
    uint8_t kind=City(c)->kind;
    if(kind!=1 && kind!=3 && kind!=5) {
        int32_t entry=kind==0?1:kind==2?19:kind==4?13:0;
        c->draw->centered(c->draw->userData,47,entry,
            Add(*c->screenWidth,-240)/2,Add(*c->screenHeight,-46),240,
            *c->fontBlack,0,*c->originX,*c->originY);
        return;
    }
    int32_t x=Add(*c->screenWidth,-500)/2;
    int32_t y=Add(*c->screenHeight,-108);
    if(City(c)->isOpen==0) {
        *c->textWidth=0;
        ClosedRow(c,object,x,y,false);
        ClosedRow(c,object,x,y,true);
        c->draw->border(c->draw->userData,0,Add(x,50),Add(y,68),400,20,
            *c->focusSecondary!=0,*c->originX,*c->originY);
        c->draw->amount(c->draw->userData,8,0,City(c)->costToOpen,
            Add(x,60),Add(y,73),*c->fontBlack,0);
        uint8_t route=City(c)->routeId;
        if(route<50) Text(c,c->routes[route].kind==EmpireRouteLand?6:7,
            Add(Add(x,60),*c->textWidth),Add(y,73),false);
        return;
    }
    OpenRow(c,object,x,y,false);
    c->draw->line(c->draw->userData,Add(x,240),Add(y,15),Add(x,240),Add(y,90),0);
    OpenRow(c,object,x,y,true);
}
