#include "ui/ResourceSettingsLive.h"
#include "commerce/ResourceIds.h"
#include "scenario/PlayerRecord.h"
#include "commerce/TradeIds.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static ScenarioPlayerRuntime*Player(const ResourceSettingsLive*c){return (ScenarioPlayerRuntime*)(void*)c->players+*c->currentPlayer;}
static int32_t X(const ResourceSettingsLive*c,int32_t d){return Add(*c->g.panelX,d);}
static int32_t Y(const ResourceSettingsLive*c,int32_t d){return Add(*c->g.panelY,d);}
static int32_t Cx(const ResourceSettingsLive*c,int32_t d){return Add(X(c,d),*c->g.textWidth);}
/* Native resource switch maps: 55BB14, 55BB28, 55BB3C, 55BB50, 55BB64. */
static int Special(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
static int Units(int32_t r){return Special(r)||r==28||r==10||r==36;}
static void Text(const ResourceSettingsLive*c,int32_t e,int32_t xp,int32_t yp){c->draw->text(c->draw->userData,0x36,e,xp,yp,c->g.fonts[0],0,*c->g.originX,*c->g.originY);}
static void Centered(const ResourceSettingsLive*c,int32_t e,int32_t dx,int32_t dy,int32_t width){c->draw->centered(c->draw->userData,0x36,e,X(c,dx),Y(c,dy),width,c->g.fonts[0],0,*c->g.originX,*c->g.originY);}
static void Number(const ResourceSettingsLive*c,int32_t v,int32_t xp,int32_t yp){c->draw->number(c->draw->userData,v,'@',c->numberSuffix,xp,yp,c->g.fonts[0],0,*c->g.originX,*c->g.originY);}
static void Amount(const ResourceSettingsLive*c,int32_t v,int32_t xp,int32_t yp){c->amount(c->user,8,0x38,v,xp,yp,c->g.fonts[0],0);}
static void Border(const ResourceSettingsLive*c,int32_t dx,int32_t dy,int32_t w,int32_t h,int32_t flags){c->draw->border(c->draw->userData,0,X(c,dx),Y(c,dy),w,h,flags,*c->g.originX,*c->g.originY);}
static int ImportLabel(const ResourceSettingsLive*c,int*on){
    if(c->canImport(c->user,*c->resource))return 0x27;
    int32_t e=c->potentialImport(c->user,*c->resource)?0x22:0x29;*on=0;return e;
}
static int ExportLabel(const ResourceSettingsLive*c,int*on){
    if(c->canExport(c->user,*c->resource))return 0x28;
    int32_t e=c->potentialExport(c->user,*c->resource)?0x23:0x2a;*on=0;return e;
}
static void Industry(const ResourceSettingsLive*c,int32_t i){
    *c->g.textWidth=0;
    if(!c->canProduce(c->user,i)){Text(c,0x19,X(c,0x62),Y(c,0xac));return;}
    int32_t total=c->industryTotal[i];
    if(total<=0){Text(c,7,X(c,0x62),Y(c,0xac));return;}
    int32_t e;
    if(Player(c)->resourcePermissions[*c->resource]==1){Number(c,total,X(c,0x62),Y(c,0xac));e=c->industryTotal[i]==1?10:11;}
    else if(total==c->industryActive[i]){Number(c,total,X(c,0x62),Y(c,0xac));e=c->industryTotal[i]==1?8:9;}
    else{
        Number(c,c->industryActive[i],X(c,0x62),Y(c,0xac));
        Text(c,0xc,Cx(c,0x62),Y(c,0xac));
        Number(c,Sub(c->industryTotal[i],c->industryActive[i]),Cx(c,0x62),Y(c,0xac));
        e=c->industryActive[i]==1?0xd:0xe;
    }
    Text(c,e,Cx(c,0x62),Y(c,0xac));
}
/* The centered labels sit at 0x26 and 0x14E, not at one offset from dx. */
static void TradeState(const ResourceSettingsLive*c,int32_t e,int32_t status,int32_t dx,int32_t centeredDx){
    if(Player(c)->tradeStatus[*c->resource]!=status){Centered(c,e,centeredDx,0xdd,200);return;}
    *c->g.textWidth=0;
    Text(c,e,X(c,dx+0x1f),Y(c,0xdd));
    int32_t r=*c->resource, n=Player(c)->tradeAmountHundreds[r];
    if(Special(r))Amount(c,n,Cx(c,dx+0x18),Y(c,0xdd));
    else Number(c,Units(r)?n:n*100,Cx(c,dx+0x1a),Y(c,0xdd));
}
/* 0055AD30 */
void ResourceSettingsDrawLive(const ResourceSettingsLive*c){
    const WindowDrawOperations*d=c->draw;
    Player(c)->resourceSettingsSeen=1;
    d->panel(d->userData,X(c,0x10),Y(c,0x80),0x26,0xf);
    d->sprite(d->userData,Add(*c->resourceImageBase,*c->resource),X(c,0x1a),Y(c,0x88));
    d->text(d->userData,0x17,*c->resource,X(c,0x3c),Y(c,0x89),c->g.fonts[FontTitle],0,*c->g.originX,*c->g.originY);
    int impOn=1,expOn=1,imp,exp;
    switch(Player(c)->tradeStatus[*c->resource]){
    case TradeStatusNone:imp=ImportLabel(c,&impOn);exp=ExportLabel(c,&expOn);break;
    case TradeStatusImport:imp=0x13;exp=ExportLabel(c,&expOn);break;
    case TradeStatusExport:exp=0x14;imp=ImportLabel(c,&impOn);break;
    case TradeStatusImportAsNeeded:imp=0x2b;exp=ExportLabel(c,&expOn);break;
    default:exp=0x2c;imp=ImportLabel(c,&impOn);break;
    }
    int32_t i=*c->resource==Straw?1:*c->resource;
    Industry(c,i);
    int32_t r=*c->resource, stock=(int32_t)Player(c)->resourcesStored[r];
    *c->g.textWidth=0;
    if(Special(r))Amount(c,stock/100,X(c,0x62),Y(c,0xc0));
    else Number(c,Units(r)?stock/100:stock,X(c,0x62),Y(c,0xc0));
    Text(c,0xf,Cx(c,0x62),Y(c,0xc0));
    /* If import was focused but disabled, the native path skips the second focus comparison. */
    int32_t focus=*c->tradeFocus;
    if(impOn)Border(c,0x1a,0xd4,0x123,0x1e,focus==1?0xf800:0);
    if(expOn)Border(c,0x141,0xd4,0x123,0x1e,(!(focus==1&&!impOn)&&*c->tradeFocus==2)?0xf800:0);
    TradeState(c,imp,1,0,0x26);
    TradeState(c,exp,2,0x12c,0x14e);
    if(c->industryTotal[i]>0){
        Border(c,0x62,0xfa,0x1b0,0x1e,*c->g.focus!=0);
        Centered(c,Player(c)->resourcePermissions[*c->resource]==0?0x10:0x11,0x72,0x103,400);
    }
    Border(c,0x62,0x120,0x1b0,0x32,*c->stockpileFocus!=0);
    int32_t label=Player(c)->resourceStockpiled[*c->resource]==0?0x1c:0x1a;
    Centered(c,label,0x72,0x128,400);
    Centered(c,label+1,0x72,0x13c,400);
}
