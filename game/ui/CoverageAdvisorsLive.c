#include "ui/CoverageAdvisorsLive.h"
static int32_t Add(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b) {return (int32_t)((uint32_t)a*(uint32_t)b);}
static const ScenarioPlayerRuntime *Player(const CoverageAdvisorLive *c) {return &c->players[*c->currentPlayer];}
static void Label(const CoverageAdvisorLive *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t font) {
    UiTextDrawLanguage(c->text,c->fontById(c->user,font),group,entry,Add(*c->left,x),Add(*c->top,y),font,0,*c->originX,*c->originY);
}
static void Centered(const CoverageAdvisorLive *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width) {
    int32_t font=*c->smallFont;
    UiTextDrawCenteredLanguage(c->text,c->fontById(c->user,font),group,entry,Add(*c->left,x),Add(*c->top,y),width,font,0,*c->originX,*c->originY);
}
static void Number(const CoverageAdvisorLive *c,int32_t value,int32_t x,int32_t y) {
    BitmapTextDrawNumberCenteredNative(c->number,c->scratchText,value,'@',c->suffix,Add(*c->left,x),Add(*c->top,y),100,*c->smallFont,0);
}
static void Amount(const CoverageAdvisorLive *c,int32_t value,int32_t x,int32_t y) {
    int32_t font=*c->smallFont;
    UiTextDrawNumber(c->text,c->fontById(c->user,font),value,'@',c->suffix,Add(*c->left,x),Add(*c->top,y),font,0,*c->originX,*c->originY);
}
static void Multiline(const CoverageAdvisorLive *c,int32_t group,int32_t entry,int32_t y) {
    int32_t font=*c->normalFont;
    InfoUiDrawMultiline(c->layout,c->wrapped,c->fontById(c->user,font),group,entry,Add(*c->left,60),Add(*c->top,y),512,font,0,*c->originX,*c->originY);
}
static void Inner(const CoverageAdvisorLive *c,int32_t y,int32_t height) {
    InfoLayoutDrawInnerPanel(c->layout,Add(*c->left,32),Add(*c->top,y),36,height,*c->originX,*c->originY);
}
static int Begin(const CoverageAdvisorLive *c,int32_t height,int32_t icon,int32_t group) {
    int32_t step=Add(5,Mul(*c->animation,-1));
    int32_t x=*c->originX,y=*c->originY;
    *c->left=x;*c->top=y;*c->width=40;*c->height=height;
    if(step>=5) return 0;
    if(step>0) {
        GraphicsDrawRect(c->graphics,Add(x,step*16),Add(y,step*8),(40-2*step)*16,(height-2*step)*16,0);
        return 0;
    }
    PanelFrameDrawNative(c->panel,x,y,40,height);
    ImageDraw(c->images,Add(*c->imageBase,icon),Add(*c->left,10),Add(*c->top,10));
    Label(c,group,0,60,12,*c->titleFont);
    return 1;
}
static int32_t CoverageText(int32_t value,int32_t zero,int32_t low,int32_t full) {return value==0?zero:value>=100?full:Add(value/10,low);}
void AdvisorEducationCoverageLive(const CoverageAdvisorLive *c) {
    if(!Begin(c,16,7,0x39)) return;
    *c->textWidth=0;
    Label(c,0x39,1,180,86,*c->normalFont);
    Label(c,0x39,2,290,86,*c->normalFont);
    Label(c,0x39,3,478,86,*c->normalFont);
    Inner(c,100,3);
    static const int32_t indices[2]={51,53}; /* (705808/705810 - 70573C)/4 */
    static const int32_t factors[2]={300,800};
    for(int32_t i=0;i<2;++i) {
        int32_t y=105+i*20;
        Label(c,0x39,28+i,40,y,*c->smallFont);
        Number(c,c->serviceCounts[indices[i]],150,y);
        *c->textWidth=0;
        Amount(c,Mul(c->serviceCounts[indices[i]],factors[i]),280,y);
        Label(c,0x39,i?6:4,Add(280,*c->textWidth),y,*c->smallFont);
        Centered(c,0x39,CoverageText(c->coverage[5+i],7,8,18),420,y,200);
    }
    const ScenarioPlayerRuntime *p=Player(c);
    int32_t mode=p->educationDemand,a=p->housesRequiringSchool,b=p->housesRequiringLibrary,entry;
    if(mode==1) entry=19+(a!=0);
    else if(mode==2) entry=21+(b!=0);
    else if(mode==3) entry=23;
    else if(!a) entry=24;
    else if(!b) entry=25+(c->coverage[5]<100);
    else entry=c->coverage[5]<=c->coverage[6]?26:27;
    Multiline(c,0x39,entry,180);
}
void AdvisorEntertainmentCoverageLive(const CoverageAdvisorLive *c) {
    c->updateEntertainment(c->user,0);
    c->calculateCulture(c->user);
    if(!Begin(c,19,8,0x3a)) return;
    Label(c,0x3a,1,180,42,*c->normalFont);
    Label(c,0x3a,55,180,62,*c->normalFont);
    Label(c,0x3a,2,260,62,*c->normalFont);
    Label(c,0x3a,3,340,62,*c->normalFont);
    Label(c,0x3a,4,480,62,*c->normalFont);
    Inner(c,76,8);
    static const struct {int32_t index,label,factor;} rows[5]={
        {31,47,400},{30,48,700},{33,49,1200},{32,50,5000},{226,56,7500}};
    for(int32_t i=0;i<5;++i) {
        const ScenarioPlayerRuntime *const shows=Player(c);
        int32_t value=i<4?shows->venueShows[i][0]:shows->festivalSquareShows,y=80+i*24;
        Label(c,0x3a,rows[i].label,40,y,*c->smallFont);
        Number(c,c->serviceCounts[rows[i].index],150,y);
        Number(c,value,230,y);
        *c->textWidth=0;
        Amount(c,Mul(c->serviceCounts[rows[i].index],rows[i].factor),340,y);
        Label(c,0x3a,5,Add(340,*c->textWidth),y,*c->smallFont);
        Centered(c,0x3a,CoverageText(c->coverage[i],35,36,46),470,y,100);
    }
    const ScenarioPlayerRuntime *p=Player(c);
    int32_t count=p->housesMissingMoreEntertainment,entry;
    if(count<p->housesMissingEntertainment) entry=10;
    else if(!count) entry=7+(p->entertainmentAdviceFlag!=0);
    else {
        int32_t mode=p->entertainmentAdviceMode;
        entry=mode==0?9:mode==1?11:mode==2?12:mode==3?13:14;
    }
    Multiline(c,0x3a,entry,220);
}
