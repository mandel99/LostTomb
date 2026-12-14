#include "ui/RequestAdvisorLive.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
_Static_assert(offsetof(ScenarioEvent,itemRuntimeValue)==4,"request item");
_Static_assert(offsetof(ScenarioEvent,amountRuntimeValue)==12,"request amount");
_Static_assert(offsetof(ScenarioEvent,routeRuntimeValue)==28,"request route");
_Static_assert(sizeof(EmpireCityRecord)==106,"empire city stride");
_Static_assert(offsetof(EmpireCityRecord,nameId)==3,"city name");
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static const ScenarioPlayerRuntime*Player(const RequestAdvisorLive*c){return (const ScenarioPlayerRuntime*)(const void*)c->players+*c->currentPlayer;}
static int32_t X(const RequestAdvisorLive*c,int32_t d){return Add(*c->g.panelX,d);}
static int32_t Y(const RequestAdvisorLive*c,int32_t d){return Add(*c->g.panelY,d);}
static int32_t CursorX(const RequestAdvisorLive*c,int32_t d){return Add(X(c,d),*c->g.textWidth);}
/* Three native byte switch maps at 524800, 524814, 524828 agree. */
static int Unscaled(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
static void Text(const RequestAdvisorLive*c,int32_t group,int32_t entry,int32_t xp,int32_t yp,int32_t font){c->draw->text(c->draw->userData,group,entry,xp,yp,c->g.fonts[font],0,*c->g.originX,*c->g.originY);}
static void Number(const RequestAdvisorLive*c,int32_t n,int32_t xp,int32_t yp,int32_t font){c->draw->number(c->draw->userData,n,'@',c->numberSuffix,xp,yp,c->g.fonts[font],0,*c->g.originX,*c->g.originY);}
static void Multiline(const RequestAdvisorLive*c,int32_t entry,int32_t xp,int32_t yp,int32_t w,int32_t font){c->multiline(c->user,0x34,entry,xp,yp,w,c->g.fonts[font],0,*c->g.originX,*c->g.originY);}
static void RequestBorder(const RequestAdvisorLive*c,int32_t row){c->draw->border(c->draw->userData,0,X(c,0x26),Y(c,row+0x60),0x230,0x28,0,*c->g.originX,*c->g.originY);}
static void DrawRoute(const RequestAdvisorLive*c,const ScenarioEvent*e,int32_t row){
    int32_t city=c->routeCity(c->user,e->routeRuntimeValue);
    int32_t amount=e->amountRuntimeValue;
    int32_t months=c->monthsUntilDue(c->user,e);
    RequestBorder(c,row);
    int32_t route=e->routeRuntimeValue;
    int sea=route>=0&&route<50&&c->routeRecords[route*0x144]==2;
    c->draw->sprite(c->draw->userData,Add(*c->routeImageBase,sea),X(c,0x32),Y(c,row+0x6a));
    *c->g.textWidth=0;
    Text(c,0x34,sea?0x50:0x48,X(c,0x50),Y(c,row+0x66),FontHeading);
    Text(c,*c->alternateCityNames?0x15:0xc3,c->cities[city].nameId,CursorX(c,0x50),Y(c,row+0x66),FontHeading);
    *c->g.textWidth=0;
    Text(c,0x34,amount<46?0x49:amount<89?0x4a:0x4b,X(c,0x50),Y(c,row+0x78),FontHeading);
    c->amount(c->user,8,4,months,CursorX(c,0x50),Y(c,row+0x78),c->g.fonts[FontHeading],0);
}
static void DrawGoods(const RequestAdvisorLive*c,const ScenarioEvent*e,int32_t row){
    int32_t amount=e->amountRuntimeValue,r=e->itemRuntimeValue;
    if(!Unscaled(r)&&r!=28&&r!=10&&r!=36)amount=Mul(amount,100);
    RequestBorder(c,row);
    c->draw->sprite(c->draw->userData,Add(*c->resourceImageBase,r==36?21:r),X(c,0x28),Y(c,row+0x64));
    *c->g.textWidth=0;
    Number(c,amount,X(c,0x42),Y(c,row+0x66),FontHeading);
    int32_t label=(Unscaled(r)||((r==28||r==10)&&amount>1))?Add(r,0x36):r;
    Text(c,0x17,label,CursorX(c,0x42),Y(c,row+0x66),FontHeading);
    /* Native pushes drawing coordinates/font before querying the event's months. */
    int32_t yp=Y(c,row+0x66),xp=X(c,0x136),font=c->g.fonts[FontHeading];
    int32_t months=c->monthsLeft(c->user,e);
    c->amount(c->user,8,4,months,xp,yp,font,0);
    Text(c,0xc,2,CursorX(c,0x136),Y(c,row+0x66),FontHeading);
    *c->g.textWidth=0;
    int32_t available;
    if(r==36){
        Number(c,Player(c)->treasury,X(c,0x28),Y(c,row+0x78),FontHeading);
        Text(c,0x34,0x2c,CursorX(c,0x28),Y(c,row+0x78),FontHeading);
        available=Player(c)->treasury; /* reread after text callback */
    }else{
        available=(int32_t)Player(c)->resourcesStored[r];
        if(Unscaled(r)||r==28||r==10)available/=100;
        Number(c,available,X(c,0x28),Y(c,row+0x78),FontHeading);
        Text(c,0x34,0x2b,CursorX(c,0x28),Y(c,row+0x78),FontHeading);
    }
    Text(c,0x34,available<amount?0x30:0x2f,CursorX(c,0x50),Y(c,row+0x78),FontHeading);
}
/* 00523EA0 */
void RequestAdvisorDrawLive(const RequestAdvisorLive*c){
    const WindowDrawOperations*d=c->draw;
    c->updateGiftCosts(c->user);
    int32_t ticks=Sub(5,*c->g.openTicks),ox=*c->g.originX,oy=*c->g.originY;
    *c->g.panelX=ox;*c->g.panelY=oy;*c->g.panelWidth=40;*c->g.panelHeight=27;
    if(ticks>=5)return;
    if(ticks>0){d->rect(d->userData,Add(ox,ticks*16),Add(oy,ticks*8),(40-2*ticks)*16,(27-2*ticks)*16,0);return;}
    d->panel(d->userData,ox,oy,40,27);
    d->sprite(d->userData,Add(*c->advisorImageBase,2),X(c,10),Y(c,10));
    *c->g.textWidth=0;
    Text(c,0x34,0x51,X(c,0x3c),Y(c,12),FontTitle);
    int32_t xp=CursorX(c,0x3c),yp=Y(c,12),font=c->g.fonts[FontTitle];
    const uint8_t*name=c->playerName(c->user);
    c->drawName(c->user,name,xp,yp,font,0);
    *c->g.textWidth=0;
    Text(c,0x34,0,X(c,0x3c),Y(c,0x2c),FontNormal);
    Number(c,Player(c)->kingdomRating,CursorX(c,0x3c),Y(c,0x2c),FontNormal);
    Multiline(c,Player(c)->kingdomRating/5+0x16,X(c,0x3c),Y(c,0x3c),0x220,FontNormal);
    d->innerPanel(d->userData,X(c,0x20),Y(c,0x5a),0x24,0xe,*c->g.originX,*c->g.originY);
    int32_t row=0;
    for(const ScenarioEvent*e=c->nextRequest(c->user,0);e;e=c->nextRequest(c->user,e)){
        if(!c->enabled(c->user,e))continue;
        if(row>=210)break;
        if(e->itemRuntimeValue==37)DrawRoute(c,e,row);else DrawGoods(c,e,row);
        row+=42;
    }
    if(row==0)Multiline(c,0x15,X(c,0x40),Y(c,0xa0),0x200,FontHeading);
}
