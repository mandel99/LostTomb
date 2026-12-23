#include "ui/FinanceAdvisorLive.h"

#include <stddef.h>
/* 0052A250: finance advisor. Native callbacks may update window globals;
 * read them again on each draw, rather than snapshotting the entire panel. */
static const CityRecord *Player(const FinanceAdvisorLive *c)
{
    return &c->players[*c->currentPlayer];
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
/* Text entry and row y. */
static const struct {uint16_t entry,y;} rows[]={
    {8,0x8c},
    {9,0x9b},
    {0x14,0xaa},
    {0x18,0xb9},
    {0xa,0xcb},
    {0xb,0xe3},
    {0xc,0xf2},
    {0xd,0x101},
    {0xe,0x110},
    {0xf,0x11f},
    {0x10,0x12e},
    {0x15,0x13d},
    {0x16,0x14c},
    {0x11,0x15e},
    {0x12,0x175},
    {0x13,0x18c}
};
/* The previous-year and current-year fields of a row, read as it is drawn. */
static void RowValues(const CityRecord *p,unsigned row,int32_t *left,int32_t *right)
{
    switch(row) {
    case 0:*left=(int32_t)p->taxesPreviousYear;*right=(int32_t)p->taxesCurrentYear;break;
    case 1:*left=(int32_t)p->tradeIncomePreviousYear;*right=(int32_t)p->tradeIncomeCurrentYear;break;
    case 2:*left=(int32_t)p->carriedIncomePreviousYear;*right=(int32_t)p->carriedIncomeCurrentYear;break;
    case 3:*left=(int32_t)p->goldIncomePreviousYear;*right=(int32_t)p->goldIncomeCurrentYear;break;
    case 4:*left=(int32_t)p->incomePreviousYear;*right=(int32_t)p->incomeCurrentYear;break;
    case 5:*left=(int32_t)p->tradeExpensePreviousYear;*right=(int32_t)p->tradeExpenseCurrentYear;break;
    case 6:*left=(int32_t)p->wagesPreviousYear;*right=(int32_t)p->wagesExpenseCurrentYear;break;
    case 7:*left=(int32_t)p->constructionPreviousYear;*right=(int32_t)p->constructionCurrentYear;break;
    case 8:*left=(int32_t)p->interestPreviousYear;*right=(int32_t)p->interestExpenseCurrentYear;break;
    case 9:*left=(int32_t)p->salaryPreviousYear;*right=(int32_t)p->salaryExpenseCurrentYear;break;
    case 10:*left=(int32_t)p->sundriesPreviousYear;*right=(int32_t)p->sundriesCurrentYear;break;
    case 11:*left=(int32_t)p->tributeDue;*right=(int32_t)p->provisionalTribute;break;
    case 12:*left=(int32_t)p->specialExpensesPreviousYear;*right=(int32_t)p->specialExpensesCurrentYear;break;
    case 13:*left=(int32_t)p->expensesPreviousYear;*right=(int32_t)p->expensesCurrentYear;break;
    case 14:*left=(int32_t)p->netPreviousYear;*right=(int32_t)p->netCurrentYear;break;
    case 15:*left=(int32_t)p->treasuryCopy;*right=(int32_t)p->balanceCurrentYear;break;
    default:*left=0;*right=0;break;
    }
}
void FinanceAdvisorDrawLive(FinanceAdvisorLive *c)
{
    int32_t tax=*c->taxRate;
    const CityRecord *const p=Player(c);
    if ((uint16_t)p->templeComplexPlaced!=0 &&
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
        int32_t left,right;
        RowValues(Player(c),i,&left,&right);
        Number(c,left,c->spaceText,0x122,rows[i].y,FontNormal);
        RowValues(Player(c),i,&left,&right);
        Number(c,right,c->spaceText,0x1ae,rows[i].y,FontNormal);
    }
}
