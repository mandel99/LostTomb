#include "ui/FinanceAdvisorLive.h"

#include <stddef.h>
/* 0052A250: finance advisor. Native callbacks may update window globals;
 * read them again on each draw, rather than snapshotting the entire panel. */
static const ScenarioPlayerRuntime *Player(const FinanceAdvisorLive *c)
{
    return &c->players[*c->currentPlayer].player;
}
static uint32_t Rd(const FinanceAdvisorLive *c, unsigned off)
{
    const uint8_t *p=(const uint8_t *)(const void *)Player(c)+off;
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static int32_t Add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t Px(const FinanceAdvisorLive *c,int32_t x) { return Add(*c->g.panelX,x); }
static int32_t Py(const FinanceAdvisorLive *c,int32_t y) { return Add(*c->g.panelY,y); }
static void Text(FinanceAdvisorLive *c,int entry,int x,int y,int font)
{
    c->draw->text(c->draw->userData,0x3c,entry,Px(c,x),Py(c,y),c->g.fonts[font],0,
                  *c->g.originX,*c->g.originY);
}
static void Number(FinanceAdvisorLive *c,int32_t value,const char *suffix,int x,int y,int font)
{
    c->draw->number(c->draw->userData,value,'@',suffix,Px(c,x),Py(c,y),c->g.fonts[font],0,
                    *c->g.originX,*c->g.originY);
}
static void Amount(FinanceAdvisorLive *c,int32_t value,int x,int y,int font)
{
    c->amount(c->userData,8,0,value,Px(c,x),Py(c,y),c->g.fonts[font],0);
}
static void Lines(FinanceAdvisorLive *c,int y)
{
    c->draw->line(c->draw->userData,Px(c,0x118),Py(c,y),Px(c,0x15e),Py(c,y),0);
    c->draw->line(c->draw->userData,Px(c,0x1a4),Py(c,y),Px(c,0x1ea),Py(c,y),0);
}
/* Text entry, row y, and the previous-year and current-year fields. */
static const struct {uint16_t entry,y,left,right;} rows[]={
    {8,0x8c,offsetof(ScenarioPlayerRuntime,taxesPreviousYear),
        offsetof(ScenarioPlayerRuntime,taxesCurrentYear)},
    {9,0x9b,offsetof(ScenarioPlayerRuntime,tradeIncomePreviousYear),
        offsetof(ScenarioPlayerRuntime,tradeIncomeCurrentYear)},
    {0x14,0xaa,offsetof(ScenarioPlayerRuntime,carriedIncomePreviousYear),
        offsetof(ScenarioPlayerRuntime,carriedIncomeCurrentYear)},
    {0x18,0xb9,offsetof(ScenarioPlayerRuntime,goldIncomePreviousYear),
        offsetof(ScenarioPlayerRuntime,goldIncomeCurrentYear)},
    {0xa,0xcb,offsetof(ScenarioPlayerRuntime,incomePreviousYear),
        offsetof(ScenarioPlayerRuntime,incomeCurrentYear)},
    {0xb,0xe3,offsetof(ScenarioPlayerRuntime,tradeExpensePreviousYear),
        offsetof(ScenarioPlayerRuntime,tradeExpenseCurrentYear)},
    {0xc,0xf2,offsetof(ScenarioPlayerRuntime,wagesPreviousYear),
        offsetof(ScenarioPlayerRuntime,wagesExpenseCurrentYear)},
    {0xd,0x101,offsetof(ScenarioPlayerRuntime,constructionPreviousYear),
        offsetof(ScenarioPlayerRuntime,constructionCurrentYear)},
    {0xe,0x110,offsetof(ScenarioPlayerRuntime,interestPreviousYear),
        offsetof(ScenarioPlayerRuntime,interestExpenseCurrentYear)},
    {0xf,0x11f,offsetof(ScenarioPlayerRuntime,salaryPreviousYear),
        offsetof(ScenarioPlayerRuntime,salaryExpenseCurrentYear)},
    {0x10,0x12e,offsetof(ScenarioPlayerRuntime,sundriesPreviousYear),
        offsetof(ScenarioPlayerRuntime,sundriesCurrentYear)},
    {0x15,0x13d,offsetof(ScenarioPlayerRuntime,tributeDue),
        offsetof(ScenarioPlayerRuntime,provisionalTribute)},
    {0x16,0x14c,offsetof(ScenarioPlayerRuntime,specialExpensesPreviousYear),
        offsetof(ScenarioPlayerRuntime,specialExpensesCurrentYear)},
    {0x11,0x15e,offsetof(ScenarioPlayerRuntime,expensesPreviousYear),
        offsetof(ScenarioPlayerRuntime,expensesCurrentYear)},
    {0x12,0x175,offsetof(ScenarioPlayerRuntime,netPreviousYear),
        offsetof(ScenarioPlayerRuntime,netCurrentYear)},
    {0x13,0x18c,offsetof(ScenarioPlayerRuntime,treasuryCopy),
        offsetof(ScenarioPlayerRuntime,balanceCurrentYear)}
};
void FinanceAdvisorDrawLive(FinanceAdvisorLive *c)
{
    int32_t tax=*c->taxRate;
    const ScenarioPlayerRuntime *const p=Player(c);
    if ((uint16_t)p->templeComplexEnabled!=0 &&
        c->buildingGroupIndex(c->userData,p->templeComplexBuildingId)==1) {
        tax=Add(tax,-5); if(tax<0) tax=0;
    }
    int32_t diff=(int32_t)(5u-(uint32_t)*c->g.openTicks);
    int32_t x=*c->g.originX,y=*c->g.originY;
    *c->g.panelX=x; *c->g.panelY=y;
    *c->g.panelWidth=40; *c->g.panelHeight=27;
    if(diff>=5) return;
    if(diff>0) {
        c->draw->rect(c->draw->userData,Add(x,diff*16),Add(y,diff*8),(40-2*diff)*16,(27-2*diff)*16,0);
        return;
    }
    c->draw->panel(c->draw->userData,x,y,40,27);
    c->draw->sprite(c->draw->userData,Add(*c->advisorImageBase,10),Px(c,10),Py(c,10));
    Text(c,0,0x3c,0xc,FontTitle);
    c->draw->innerPanel(c->draw->userData,Px(c,0x40),Py(c,0x30),34,4,*c->g.originX,*c->g.originY);
    c->separator(c->userData,Px(c,0x40),Py(c,0x68),34);
    *c->g.textWidth=0;
    if(Player(c)->treasury<0) {
        Text(c,3,0x46,0x35,FontHighlight);
        Amount(c,(int32_t)(0u-(uint32_t)Player(c)->treasury),Add(0x48,*c->g.textWidth),0x35,FontHighlight);
    } else {
        Text(c,2,0x46,0x35,FontHeading);
        Amount(c,Player(c)->treasury,Add(0x48,*c->g.textWidth),0x35,FontHeading);
    }
    Text(c,1,0x46,0x4c,FontHeading);
    *c->g.textWidth=0;
    Number(c,Player(c)->taxRate,c->percentText,0xf0,0x4c,FontHeading);
    Text(c,4,Add(0xf0,*c->g.textWidth),0x4c,FontHeading);
    Amount(c,(int32_t)Player(c)->taxForecast,Add(0xf0,*c->g.textWidth),0x4c,FontHeading);
    *c->g.textWidth=0;
    Number(c,(int32_t)Player(c)->taxCoverage[2],c->percentText,0x46,0x62,FontHeading);
    Text(c,5,Add(0x46,*c->g.textWidth),0x62,FontHeading);
    *c->g.textWidth=0;
    Number(c,(int32_t)(Player(c)->taxesUncollected[1]+Player(c)->taxesUncollected[0]),
        c->debenShortText,0x16d,0x62,FontHeading);
    Text(c,0x17,Add(0x16d,*c->g.textWidth),0x62,FontHeading);
    Text(c,6,0x10e,0x7d,FontNormal);
    Text(c,7,0x190,0x7d,FontNormal);
    for(unsigned i=0;i<sizeof rows/sizeof rows[0];++i) {
        if(i==4) Lines(c,0xc6);
        if(i==13) Lines(c,0x159);
        if(rows[i].entry==0xe) *c->g.textWidth=0;
        Text(c,rows[i].entry,0x50,rows[i].y,FontNormal);
        if(rows[i].entry==0xe)
            Number(c,tax,c->percentText,Add(0x50,*c->g.textWidth),rows[i].y,FontNormal);
        Number(c,(int32_t)Rd(c,rows[i].left),c->spaceText,0x122,rows[i].y,FontNormal);
        Number(c,(int32_t)Rd(c,rows[i].right),c->spaceText,0x1ae,rows[i].y,FontNormal);
    }
}
