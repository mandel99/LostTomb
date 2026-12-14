#include "ui/WindowExtensionsLive.h"
#include "scenario/PlayerRecord.h"
void SidebarTooltipsLive(const SidebarTooltipsLiveState *c)
{
    int32_t dy=*c->rows*16-40,dx=0;
    *c->active=1;
    for(int32_t i=0;i<15;++i) {
        if(!c->available[i]||!c->enabled[40+i]) continue;
        ImageButtonsSetTooltip(*c->x+40+dx,*c->y+dy,c->buttons[i],1,40+i,*c->cursorX,*c->cursorY,c->hit);
        ImageButtonRecord *button=c->buttons[i];
        if(ImageButtonsHandleMouse(*c->x+40+dx,*c->y+dy,button,1,*c->trailingTrigger(button),c->input)) return;
        dx+=27;
    }
    *c->hover=0;
}
#define OX (*p->originX)
#define OY (*p->originY)
#define PX (*c->panelX)
#define PY (*c->panelY)
#define N (*p->fontNormal)
#define T (*p->fontTitle)
static const BitmapFont *Font(const PanelExtensions *p,int32_t id) { return p->resolveFont(p->fontContext,id); }
static void Language(const PanelExtensions *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t id)
{ UiTextDrawLanguage(p->text,Font(p,id),g,e,x,y,id,0,OX,OY); }
static void Centered(const PanelExtensions *p,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,int32_t id,uint16_t color)
{ UiTextDrawCenteredLanguage(p->text,Font(p,id),g,e,x,y,w,id,color,OX,OY); }
void UiResourceAvailabilityPanel(const WindowExtensionsLive *c)
{
    const PanelExtensions *p=c->panel;
    CityResourceDetermineAvailable(c->availability);
    int32_t d=5-*c->animation;
    PX=OX; PY=OY; *c->panelWidth=40; *c->panelHeight=27;
    if(d>=5) return;
    if(d>0) { GraphicsDrawRect(c->graphics,OX+d*16,OY+d*8,(40-2*d)*16,(27-2*d)*16,0); return; }
    PanelFrameDrawNative(p->panel,OX,OY,40,27);
    ImageDraw(p->image,*c->resourceIconBase+4,PX+10,PY+10);
    Language(p,0x36,0,PX+60,PY+12,T);
    if(!((const ScenarioPlayerRuntime *)(const void *)p->players+*p->currentPlayer)->resourceListFilter) Language(p,0x36,1,PX+100,PY+38,N);
    else { Language(p,0x36,0x16,PX+175,PY+38,N); Language(p,0x36,0x17,PX+275,PY+38,N); }
}
void UiEmpireTradeWindow(const WindowExtensionsLive *c)
{
    const PanelExtensions *p=c->panel;
    const EmpireWindowState *e=c->empire;
    EmpireWindowDrawBorder(e,c->empireOps);
    GraphicsFillRect(c->graphics,10,*e->screenHeight-116,*e->screenWidth-20,115,0xf73b);
    GraphicsDrawRaisedRect(c->graphics,10,*e->screenHeight-116,*e->screenWidth-20,115);
    int32_t y=*e->screenHeight-116;
    Language(p,0x2c,0xde,15,y,T);
    for(int i=0;i<2;++i) for(int j=0;j<4;++j)
        GraphicsDrawRaisedRect(c->graphics,15+104*i,y+30+20*j,100,18);
    c->drawEmpireControls();
    GraphicsFillRect(c->graphics,223,*e->screenHeight-114,*e->screenWidth-238,109,0xf73b);
    GraphicsDrawRaisedRect(c->graphics,223,*e->screenHeight-114,*e->screenWidth-238,109);
    c->drawEmpireDetails();
}
void UiNameEntryPanel(const WindowExtensionsLive *c)
{
    const PanelExtensions *p=c->panel;
    PanelFrameDrawNative(p->panel,OX+128,OY+160,24,8);
    Centered(p,0x1f,0,OX+128,OY+172,384,T,0);
    Language(p,0xd,5,OX+395,OY+255,N);
    int selected=*p->focused==1;
    InfoLayoutDrawBorder(p->layout,0,OX+352,OY+246,25,25,selected,OX,OY);
    Centered(p,0xd,8,OX+145,OY+256,180,N,selected?0xf800:0);
    InfoLayoutDrawInnerPanel(p->layout,OX+160,OY+208,20,2,OX,OY);
    TextCursorReset(c->textInput);
    BitmapTextDrawNative(Font(p,*p->fontWhite),c->bitmapText,c->name,OX+176,OY+216,
        *p->fontWhite,0);
    c->drawCaret(OX+176,OY+217,0xffff);
}
