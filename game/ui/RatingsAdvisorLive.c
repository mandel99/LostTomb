#include "ui/RatingsAdvisorLive.h"
#include "monuments/Stages.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>

/* The executable uses 32-bit modular addition, including signed coordinates. */
static int32_t Add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t Sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
static const ScenarioPlayerRuntime *Player(const RatingsAdvisorLive *c)
{ return (const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer; }
static int32_t Rating(const RatingsAdvisorLive *c,int32_t index)
{
    const ScenarioPlayerRuntime *p=Player(c);
    switch(index){
    case 0: return p->cultureRating;
    case 1: return p->prosperityRating;
    case 2: return p->monumentRating;
    default: return p->kingdomRating;
    }
}
static int32_t FontGroup(const RatingsAdvisorLive *c,int32_t group)
{ return (int32_t)SpriteGroupFirstImage(c->spriteGroups,group); }
static void Text(const RatingsAdvisorLive *c,int32_t group,int32_t entry,int32_t dx,int32_t dy,int32_t font)
{
    const WindowGlobals *g=c->g;
    c->o->text(c->o->userData,group,entry,Add(*g->panelX,dx),Add(*g->panelY,dy),font,0,*g->originX,*g->originY);
}
static void Number(const RatingsAdvisorLive *c,int32_t value,int32_t dx,int32_t dy)
{
    const WindowGlobals *g=c->g;
    c->o->number(c->o->userData,value,'@',c->suffixGeneral,Add(*g->panelX,dx),Add(*g->panelY,dy),g->fonts[FontNormal],0,*g->originX,*g->originY);
}
static void RatingColumn(const RatingsAdvisorLive *c,int32_t index)
{
    const WindowGlobals *g=c->g;
    const WindowDrawOperations *o=c->o;
    int32_t x=Add(*g->panelX,80+120*index),y=Add(*g->panelY,0x126);
    int32_t value=Rating(c,index);
    if(index==3) TabStripDrawTab(c->tabs,4);
    else o->border(o->userData,0,x,Sub(y,8),120,66,*g->focus==index+1,*g->originX,*g->originY);
    int32_t ox=*g->originX,oy=*g->originY;
    int32_t font=index<2?g->fonts[FontNormal]:FontGroup(c,0x27b);
    o->centered(o->userData,0x35,index+1,x,y,120,font,0,ox,oy);
    font=index==0?g->fonts[FontTitle]:FontGroup(c,0x280);
    c->numberCentered(c->user,value,'@',c->suffixCentered,x,Add(y,15),110,font,0);
    int enabled=c->goalEnabled[index]!=0;
    *g->textWidth=0;
    ox=*g->originX;oy=*g->originY;
    font=(!enabled&&index==0)?g->fonts[FontNormal]:FontGroup(c,0x27b);
    int32_t target=enabled?c->goals[index]:0;
    y=Add(y,40);
    o->number(o->userData,target,'@',c->suffixGoal,Add(x,5),y,font,0,ox,oy);
    ox=*g->originX;oy=*g->originY;
    font=FontGroup(c,0x27b);
    o->text(o->userData,0x35,5,Add(Add(x,5),*g->textWidth),y,font,0,ox,oy);
    int32_t cap=!c->goalEnabled[index]||value>=c->goals[index];
    if(index==2 && !MonumentResourcesComplete(c->storedAmounts,c->requiredAmounts)) cap=0;
    int32_t length=value<0?0:value>100?100:value;
    SpriteColumnDraw(c->columns,Add(*g->panelX,110+120*index),Add(*g->panelY,0x112),length,cap);
}
void RatingsAdvisorDrawLive(const RatingsAdvisorLive *c)
{
    const WindowGlobals *g=c->g;
    const WindowDrawOperations *o=c->o;
    int32_t x=*g->originX,y=*g->originY,gap=Sub(5,*g->openTicks);
    *g->panelX=x; *g->panelY=y; *g->panelWidth=40; *g->panelHeight=27;
    if(gap>=5) return;
    if(gap>0) {
        o->rect(o->userData,Add(x,16*gap),Add(y,8*gap),(40-2*gap)*16,(27-2*gap)*16,0);
        return;
    }
    o->panel(o->userData,x,y,40,27);
    o->sprite(o->userData,Add(*c->portraitImage,3),Add(*g->panelX,10),Add(*g->panelY,10));
    *g->textWidth=0;
    Text(c,0x35,0,60,12,g->fonts[FontTitle]);
    *g->textWidth=0;
    Text(c,0x35,6,280,17,g->fonts[FontNormal]);
    Number(c,Player(c)->population,Add(*g->textWidth,280),17);
    if(*c->populationEnabled!=0 && *c->scenarioMode==0) {
        *g->textWidth=0;
        Number(c,*c->populationGoal,280,34);
        Text(c,0x35,5,Add(*g->textWidth,280),34,g->fonts[FontNormal]);
    }
    if(*c->houseGoal!=0 && *c->scenarioMode==0) {
        *g->textWidth=0;
        Text(c,0x1d,Add(*c->houseLevel,40),430,17,g->fonts[FontNormal]);
        Number(c,*c->houseCount,Add(*g->textWidth,430),17);
        *g->textWidth=0;
        Number(c,*c->houseGoal,430,34);
        Text(c,0x35,5,Add(*g->textWidth,430),34,g->fonts[FontNormal]);
    }
    o->sprite(o->userData,*c->backgroundImage,Add(*g->panelX,60),Add(*g->panelY,48));
    for(int32_t i=0;i<4;++i) RatingColumn(c,i);
    o->innerPanel(o->userData,Add(*g->panelX,64),Add(*g->panelY,356),32,4,*g->originX,*g->originY);
    x=Add(*g->panelX,72); y=*g->panelY;
    int32_t messageY=Add(y,374),message=-1,title=-1,detail=-1,center=0;
    int32_t kind=Player(c)->selectedRating;
    switch(kind) { /* Native switch table at 004F770C. */
        case 0: messageY=Add(y,380);message=8;center=1;break;
        case 1: title=1;message=Player(c)->cultureRating>90?65:Add(Player(c)->cultureExplanation,9);break;
        case 2:
            title=2;
            if(Player(c)->prosperityRating>90) message=66;
            else {detail=Add(Player(c)->prosperityTrend,20);int32_t v=Player(c)->prosperityExplanation;if(v) message=Add(v,20);}
            break;
        case 3: title=3;message=Player(c)->monumentRating>90?67:Add(Player(c)->monumentRatingReset,55);break;
        case 4: title=4;message=Player(c)->kingdomRating>90?68:Add(Player(c)->kingdomExplanation,32);break;
        default: break;
    }
    *g->textWidth=0;
    if(title>=0) o->text(o->userData,0x35,title,x,Add(y,359),g->fonts[FontHeading],0,*g->originX,*g->originY);
    if(detail>=0) {
        int32_t ox=*g->originX,oy=*g->originY,font=FontGroup(c,0x27d);
        o->text(o->userData,0x35,detail,Add(Add(*g->panelX,72),*g->textWidth),Add(*g->panelY,359),font,0,ox,oy);
    }
    *g->textWidth=0;
    if(message>=0) {
        int32_t ox=*g->originX,oy=*g->originY,font=FontGroup(c,0x27d);
        if(center) o->centered(o->userData,0x35,message,x,messageY,496,font,0,ox,oy);
        else c->multiline(c->user,0x35,message,x,messageY,496,font,0,ox,oy);
    }
}
