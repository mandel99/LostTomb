#include "ui/PanelExtensions.h"
#include "scenario/PlayerRecord.h"
#include "ui/BuildMenu.h"

#define ADD(a,b) ((int32_t)((uint32_t)(a)+(uint32_t)(b)))
#define MUL(a,b) ((int32_t)((uint32_t)(a)*(uint32_t)(b)))
#define X(n) ADD(*c->panelX,(n))
#define Y(n) ADD(*c->panelY,(n))
#define OX (*c->originX)
#define OY (*c->originY)
#define N (*c->fontNormal)
#define T (*c->fontTitle)
#define FontWhite (*c->fontWhite)
#define A (*c->fontAlt)
static const BitmapFont *Font(const PanelExtensions *c,int32_t id)
{ return c->resolveFont(c->fontContext,id); }
static void Centered(const PanelExtensions *c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,int32_t f)
{ UiTextDrawCenteredLanguage(c->text,Font(c,f),g,e,x,y,w,f,0,OX,OY); }
static void Language(const PanelExtensions *c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t f)
{ UiTextDrawLanguage(c->text,Font(c,f),g,e,x,y,f,0,OX,OY); }
static void Border(const PanelExtensions *c,int32_t style,int32_t x,int32_t y,int32_t w,int32_t h,int32_t selected)
{ InfoLayoutDrawBorder(c->layout,style,x,y,w,h,selected,OX,OY); }
static void Inner(const PanelExtensions *c,int32_t x,int32_t y,int32_t w,int32_t h)
{ InfoLayoutDrawInnerPanel(c->layout,x,y,w,h,OX,OY); }
static void NumberCentered(const PanelExtensions *c,int32_t value,int32_t x,int32_t y,int32_t w,int32_t f)
{
    BitmapTextCenteredNativeContext draw=*c->numberDraw;
    draw.font=Font(c,f);
    BitmapTextDrawNumberCenteredNative(&draw,c->numberScratch,value,0x40,c->numberSuffix,x,y,w,f,0);
}
static void Number(const PanelExtensions *c,int32_t value,const char *suffix,int32_t x,int32_t y,int32_t f)
{ UiTextDrawNumber(c->text,Font(c,f),value,0x40,suffix,x,y,f,0,OX,OY); }
static const CityRecord *Player(const PanelExtensions *c)
{ return c->players+(uint32_t)*c->currentPlayer; }
/* 0x005253C0 */
void UiFinanceAmountButtons(const PanelExtensions *c)
{
    for(int32_t i=0;i<5;i++) Border(c,0,X(0x80+i*0x50),Y(0xd8),0x40,0x14,*c->focused==i+3);
    Border(c,0,X(0x150),Y(0x11b),0xa0,0x14,*c->focused==1);
    Border(c,0,X(0x90),Y(0x11b),0xa0,0x14,*c->focused==2);
}
/* 0x005255A0 */
void UiFinanceValuePanel(const PanelExtensions *c)
{
    PanelFrameDrawNative(c->panel,X(0x60),Y(0x90),0x1e,0xf);
    ImageDraw(c->image,ADD(*c->iconBase,0x15),X(0x80),Y(0xa0));
    Centered(c,0x34,0x45,X(0x80),Y(0xa0),0x1b0,T);
    Inner(c,X(0x70),Y(0xd0),0x1c,5);
    *c->textWidth=0;
    Language(c,0x34,0x32,X(0x90),Y(0x130),N);
    int32_t f=N;
    InfoTextDrawAmount(c->text,Font(c,f),c->amountSuffix,8,4,Player(c)->giftSent,ADD(X(0x90),*c->textWidth),Y(0x130),f,0);
    Centered(c,0xd,4,X(400),Y(0x155),0xa0,N);
}
/* 0x00525720: three gift rows (player +0x4574/78/7C costs, +0x4568/6C/70 names),
   the selected gift label and the two buttons. Only the first row has the
   "cannot afford" text; rows 2 and 3 are skipped silently. */
void UiFinanceGiftButtons(const PanelExtensions *c)
{
    const int32_t savings=Player(c)->personalSavings;
    for(int32_t i=0;i<3;i++) {
        const int32_t y=Y(0xda+i*0x14),cost=Player(c)->giftCost[i];
        if(cost>savings) {
            if(i==0) InfoUiDrawMultiline(c->layout,c->wrapped,Font(c,FontWhite),0x34,0x46,
                X(0xa0),Y(0xe0),0x160,FontWhite,0,OX,OY);
            continue;
        }
        Language(c,0x34,0x3f+i,X(0x80),y,FontWhite);
        const int32_t f=*c->focused==i+1?*c->fontSelected:FontWhite;
        *c->textWidth=0;
        Language(c,0x34,ADD(Player(c)->giftNameIndex[i],0x33+4*i),X(0xe0),y,f);
        Number(c,Player(c)->giftCost[i],c->moneySuffix,ADD(X(0xe0),*c->textWidth),y,f);
    }
    if(Player(c)->giftCost[0]<=Player(c)->personalSavings) {
        Centered(c,0x34,ADD(Player(c)->giftChoice,0x42),X(0x80),Y(0x155),0xf0,N);
        Border(c,1,X(0x80),Y(0x150),0xf0,0x14,*c->focused==4);
    }
    Border(c,1,X(0x190),Y(0x150),0xa0,0x14,*c->focused==5);
}
/* 0x005250F0 */
void UiFinanceAmountPanel(const PanelExtensions *c)
{
    static const int32_t amounts[]={0,500,2000,5000};
    PanelFrameDrawNative(c->panel,X(0x40),Y(0xa0),0x20,10);
    ImageDraw(c->image,ADD(*c->iconBase,0x15),X(0x60),Y(0xb0));
    Centered(c,0x34,0x10,X(0x50),Y(0xb0),0x1f0,T);
    Inner(c,X(0x70),Y(0xd0),0x1a,4);
    for(int32_t i=0;i<4;i++) NumberCentered(c,amounts[i],X(0x7c+0x50*i),Y(0xdd),0x40,FontWhite);
    Centered(c,0x34,0x13,X(0x1bc),Y(0xdd),0x40,FontWhite);
    Language(c,0x34,0x11,X(0x80),Y(0xf8),FontWhite);
    Number(c,Player(c)->donationAmount,c->numberSuffix,X(0x13c),Y(0xf8),FontWhite);
    Centered(c,0xd,4,X(0x150),Y(0x120),0xa0,N);
    Centered(c,0x34,0x12,X(0x90),Y(0x120),0xa0,N);
}
/* 0x00524E20 */
void UiFinanceRatesPanel(const PanelExtensions *c)
{
    PanelFrameDrawNative(c->panel,X(0x80),Y(0x20),0x18,0x19);
    ImageDraw(c->image,ADD(*c->iconBase,0x15),X(0x90),Y(0x30));
    Centered(c,0x34,0xf,X(0x90),Y(0x30),0x170,T);
    Inner(c,X(0x90),Y(0x50),0x16,0xf);
    for(int32_t i=0;i<11;i++) {
        *c->textWidth=0;
        int32_t f=*c->focused==i+2?*c->fontSelected:FontWhite;
        Language(c,0x34,i+4,X(0xb0),Y(0x5a+i*0x14),f);
        Number(c,c->rateValues[i],c->rateSuffix,ADD(X(0xb0),*c->textWidth),Y(0x5a+i*0x14),f);
    }
    const CityRecord *p=Player(c);
    int32_t entry=p->countdownValue>0?0x4d:p->rankClamped>p->initialRank?0x47:0x4c;
    int32_t f=N;
    InfoUiDrawMultiline(c->layout,c->wrapped,Font(c,f),0x34,entry,X(0x98),Y(0x150),0x150,f,0,OX,OY);
    Border(c,0,X(0xf0),Y(0x18b),0xa0,0x14,*c->focused==1);
    Centered(c,0xd,4,X(0xb0),Y(400),0x120,N);
}
/* The build menu popup layout of 0x005208F0, in pixels. */
enum {
    BuildMenuLabelLeft = 170,   /* label x left of the popup anchor */
    BuildMenuSubmenuLeft = 348, /* submenu label x left of the anchor */
    BuildMenuArrowLeft = 185,
    BuildMenuArrowTop = 40,
    BuildMenuRowTop = 34,       /* first label row below the popup y */
    BuildMenuTextTop = 37,      /* first label text below the popup y */
    BuildMenuRowHeight = 24,
    BuildMenuLabelWidth = 160,
    BuildMenuRows = 10
};
/* 0x005208F0 */
void UiBuildMenuLabels(const PanelExtensions *c)
{
    int32_t anchor=*c->popupRight;
    if(*c->popupSide==1) anchor=*c->popupLeft;
    int32_t x=ADD(anchor,-BuildMenuLabelLeft);
    for(int32_t i=0;i<BuildMenuRows;i++) {
        int32_t type=*c->focused==i+1?1:2;
        if(*c->submenu>0) type=2;
        CityLabelDrawAnimatedUi(c->popup,6,x,ADD(*c->popupY,i*BuildMenuRowHeight+BuildMenuRowTop),10,1,type,OX,OY);
        Centered(c,0xe,c->popupLabels[i],x,ADD(*c->popupY,i*BuildMenuRowHeight+BuildMenuTextTop),BuildMenuLabelWidth,N);
    }
    if(*c->submenu<=0) return;
    ImageDraw(c->image,*c->submenuArrow,ADD(anchor,-BuildMenuArrowLeft),ADD(ADD(*c->popupY,BuildMenuArrowTop),MUL(*c->submenuRow,BuildMenuRowHeight)));
    x=ADD(anchor,-BuildMenuSubmenuLeft);
    for(int32_t i=0;i<*c->submenuCount;i++) {
        CityLabelDrawAnimatedUi(c->popup,6,x,ADD(ADD(*c->popupY,BuildMenuRowTop),MUL(ADD(*c->submenuRow,i),BuildMenuRowHeight)),10,1,*c->submenuFocus==i+1?1:2,OX,OY);
        Centered(c,0xe,c->submenuLabels[ADD(i,MUL(*c->submenu,BuildMenuItems))],x,ADD(ADD(*c->popupY,BuildMenuTextTop),MUL(ADD(*c->submenuRow,i),BuildMenuRowHeight)),BuildMenuLabelWidth,N);
    }
}
/* 0x00534320: ASM returns trade amount, not the horizontal offset, for label selection. */
void UiEmpireTradeResourcePanel(const PanelExtensions *c)
{
    int32_t x=ADD(OX,0x10),y=ADD(OY,0x20);
    PanelFrameDrawNative(c->panel,x,y,0x1e,0xe);
    Centered(c,0x2c,0x53,x,ADD(y,0x10),0x1e0,T);
    for(int32_t i=0;i<16;i++) {
        int32_t resource=c->tradeResources[i];
        if(resource<0) continue;
        int32_t amount=EmpireObjectTradeAmount(c->empireObjects,*c->tradeObject,resource);
        int32_t selected=*c->focused==i+1;
        int32_t dx=i*50-(i>=8?400:0),dy=i>=8?0x78:0x3c;
        ImageDraw(c->image,ADD(*c->iconBase,resource),ADD(x,dx+0x28),ADD(y,dy));
        Border(c,0,ADD(x,dx+0x19),ADD(y,dy+0x1e),0x32,0x16,selected);
        if(amount!=0) Centered(c,0x2c,amount+0x54,ADD(x,dx+0x19),ADD(y,dy+0x24),0x32,N);
    }
    Centered(c,0xd,1,x,ADD(y,0xc4),0x1e0,N);
}
/* 0x005305E0 */
void UiEditorSignedValuePanel(const PanelExtensions *c)
{
    int32_t x=ADD(OX,0x80),y=ADD(OY,0x2c);
    PanelFrameDrawNative(c->panel,x,y,0x14,10);
    *c->textWidth=0;
    Centered(c,0x2c,0xd,ADD(x,10),ADD(y,12),0x140,T);
    Centered(c,0xd,3,x,ADD(y,0x86),0x140,N);
    Border(c,1,ADD(x,0x1e),ADD(y,0x38),100,0x1e,*c->focused==1);
    Language(c,0x14,*c->scenarioValue>=0,ADD(x,0x28),ADD(y,0x3c),T);
    Border(c,1,ADD(x,0x96),ADD(y,0x38),0x78,0x1e,*c->focused==2);
    int32_t value=*c->scenarioValue;
    NumberCentered(c,value<0?-value:value,ADD(x,0x96),ADD(y,0x3c),0x78,T);
}
/* 0x00530780 */
void UiEditorThreeValuesPanel(const PanelExtensions *c)
{
    static const int32_t divisor[]={15,30,20}, label[]={0xb3,0xbc,0xc0}, base[]={0xaa,0xbb,0xc1};
    int32_t x=OX,y=ADD(OY,0x50);
    PanelFrameDrawNative(c->panel,x,y,0x1e,0x12);
    Centered(c,0x2c,0xb2,x,ADD(y,0x14),0x1e0,T);
    Centered(c,0xd,3,x,ADD(y,0xe8),0x1e0,N);
    for(int32_t i=0;i<3;i++) {
        const uint8_t *raw=c->editorRects+i*0x1c;
        const MenuRect *rect=(const MenuRect *)(const void *)raw;
        int32_t entry=ADD(*c->editorValues[i]/divisor[i],base[i]);
        Language(c,0x2c,label[i],ADD(x,0x3c),ADD(y,rect->top+8),A);
        int32_t f=N;
        UiTextDrawCenteredInRect(c->text,Font(c,f),0x2c,entry,(const int16_t *)(const void *)rect,f,0,0,0x58,OX,OY);
        MenuDrawBorderRect(c->menu,1,rect,*c->focused==i+1,0,0x50);
    }
}
