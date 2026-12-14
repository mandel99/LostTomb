#include "ui/ResourceListLive.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "events/EventQueries.h"
#include "commerce/TradeIds.h"
_Static_assert(sizeof(SquareButtonRecord)==24,"native scroll button stride");
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static ScenarioPlayerRuntime *Player(const ResourceListLive *c){return (ScenarioPlayerRuntime *)(void *)c->players+*c->currentPlayer;}
static int32_t X(const ResourceListLive *c,int32_t a){return Add(*c->g->panelX,a);}
static int32_t Y(const ResourceListLive *c,int32_t a){return Add(*c->g->panelY,a);}
static int32_t Font(const ResourceListLive *c){return c->g->fonts[FontHeading];}
/* Selector entries reconstructed from the legacy body; the source archive
   does not contain raw table bytes at 55ACCC/55ACE0/55ACF4/55AD08/55AD1C. */
static int Special(int32_t r){return r==24||r==25||r==26||r==30||r==35;}
static int Unit(int32_t r){return Special(r)||r==10||r==28||r==36;}
static void Text(const ResourceListLive *c,int32_t group,int32_t entry,int32_t dx,int32_t dy,int32_t f){
    c->draw->text(c->draw->userData,group,entry,X(c,dx),Y(c,dy),f,0,*c->g->originX,*c->g->originY);
}
static void CenterNum(const ResourceListLive *c,int32_t value,int32_t dx,int32_t dy){
    c->numberCentered(c->draw->userData,value,'@',c->numberSuffix,X(c,dx),Y(c,dy),100,Font(c),0);
}
static void Number(const ResourceListLive *c,int32_t value,int32_t dx,int32_t dy){
    c->draw->number(c->draw->userData,value,'@',c->numberSuffix,X(c,dx),Y(c,dy),Font(c),0,*c->g->originX,*c->g->originY);
}
static void Panel(const ResourceListLive *c,int32_t dx,int32_t dy,int32_t w,int32_t h){
    c->draw->innerPanel(c->draw->userData,X(c,dx),Y(c,dy),w,h,*c->g->originX,*c->g->originY);
}
static void Border(const ResourceListLive *c,int32_t dx,int32_t dy,int32_t w,int32_t h,int32_t flags){
    c->draw->border(c->draw->userData,0,X(c,dx),Y(c,dy),w,h,flags,*c->g->originX,*c->g->originY);
}
static void Scroll(const ResourceListLive *c,SquareButtonRecord *b,int32_t dx,int32_t dy){
    void *u=c->draw->userData;
    c->squareFocus(u,X(c,dx),Y(c,dy),b,1,10);
    c->squareInput(u,X(c,dx),Y(c,dy),b,1);
    c->squareDraw(u,X(c,dx),Y(c,dy),b,1);
}
static uint32_t Query(const ResourceListLive *c,int32_t r,int32_t kind){
    /* Bind the current player's Ra WORDs on every native query. */
    const ScenarioPlayerRuntime *p=Player(c);
    int16_t a=p->raTradeBonusMonths,b=p->raTradePenaltyMonths,d=p->raTradeMinorPenaltyMonths;
    switch(kind){
        case 0:return EmpireCanImportResource(c->cities,c->limits,r,a,b,d);
        case 1:return EmpireCanExportResource(c->cities,c->limits,r,a,b,d);
        case 2:return EmpireCanImportResourcePotentially(c->cities,c->limits,r,a,b,d);
        default:return EmpireCanExportResourcePotentially(c->cities,c->limits,r,a,b,d);
    }
}
static void Availability(const ResourceListLive *c,int32_t r,int32_t dy,int32_t f){
    int32_t entry;
    /* Repeated queries are intentional; do not cache them. */
    if(Query(c,r,0)&&Query(c,r,1))entry=0x21;
    else if(Query(c,r,0))entry=0x1f;
    else if(Query(c,r,1))entry=0x20;
    else {
        if(Query(c,r,3)&&Query(c,r,2))entry=0x24;
        else if(Query(c,r,2))entry=0x22;
        else if(Query(c,r,3))entry=0x23;
        else return;
        f=c->g->fonts[FontF94];
    }
    Text(c,0x36,entry,0x144,dy,f);
}
static void Luxury(const ResourceListLive *c,int32_t mode,int32_t row,int32_t dy,int32_t counts[16]){
    int32_t n=EmpireCountLuxuryGoodsKinds(c->luxury,counts);
    Text(c,0x36,mode==1?5:0x25,0x144,dy,Font(c));
    if(mode==1)Number(c,(int32_t)Player(c)->tradeAmountHundreds[LuxuryGoods]*100,Add(0x144,*c->g->textWidth),dy);
    if(n==1){
        for(int i=0;i<16;++i)if(counts[i]!=0){Text(c,0x17,0x27+i,Add(0x144,*c->g->textWidth),dy,Font(c));break;}
    }else if(n!=0){
        /* Native writes the bottom marker first, then the top marker. */
        *c->luxuryMarkerBottom=(uint16_t)(row*22+0x4c);
        *c->luxuryMarkerTop=(uint16_t)(row*22+0x38);
        Text(c,0x36,0x2d,Add(0x144,*c->g->textWidth),dy,Font(c));
    }
}
static void TradeRow(const ResourceListLive *c,int32_t r,int32_t row,int32_t dy,int32_t counts[16]){
    int32_t stock=(int32_t)Player(c)->resourcesStored[r];
    if(Unit(r))stock/=100;
    CenterNum(c,stock,0x8c,dy);
    if(Player(c)->resourceStockpiled[r]!=0)Text(c,0x36,3,0xe8,dy,Font(c));
    int32_t f=Font(c);
    int16_t mode=Player(c)->tradeStatus[r];
    switch(mode){
        case TradeStatusNone:Availability(c,r,dy,f);return;
        case TradeStatusImport:case TradeStatusExport:{
            *c->g->textWidth=0;
            if(mode==1&&r==19){*c->g->textWidth=0;Luxury(c,mode,row,dy,counts);return;}
            Text(c,0x36,mode==1?5:6,0x144,dy,f);
            int32_t value=(int32_t)Player(c)->tradeAmountHundreds[r]*100;
            if(Unit(r))value/=100;
            if(mode==1&&Special(r))c->amount(c->draw->userData,8,0x38,value,X(c,Add(0x144,*c->g->textWidth)),Y(c,dy),Font(c),0);
            else Number(c,value,Add(0x144,*c->g->textWidth),dy);
            return;
        }
        case TradeStatusImportAsNeeded:
            if(r==19){*c->g->textWidth=0;Luxury(c,mode,row,dy,counts);}
            else Text(c,0x36,0x25,0x144,dy,f);
            return;
        default:Text(c,0x36,0x26,0x144,dy,f);return;
    }
}
void ResourceListDrawLive(const ResourceListLive *c){
    const WindowGlobals *g=c->g;const WindowDrawOperations *o=c->draw;
    int32_t *scrollField=&Player(c)->resourceScroll;
    int32_t start=*scrollField,n=*c->resourceCount;
    int32_t counts[16]={0};
    if(Add(Sub(n,start),1)<15)*scrollField=Sub(n,14);
    if(*scrollField<1)*scrollField=1;
    start=*scrollField;
    if(*g->openTicks<=5)return;
    Panel(c,0x10,0x34,0x24,0x15);
    if(*c->resourceCount>=15){Scroll(c,c->up,0x23d,0x34);Scroll(c,c->down,0x255,0x16c);Panel(c,0x251,0x4c,2,0x12);}
    *c->luxuryMarkerTop=0;*c->luxuryMarkerBottom=0;
    /* Native executes at least one row, even when count is zero. */
    for(int32_t row=0;row<15;++row){
        int32_t r=c->resourceIds[start-1],dy=row*22+0x3d;
        o->sprite(o->userData,Add(*c->resourceImageBase,r),X(c,0x16),Y(c,row*22+0x39));
        if(row==Sub(*g->focus,4))Border(c,0x14,row*22+0x36,0x23a,0x18,1);
        int32_t f=Player(c)->resourcePermissions[r]==1?g->fonts[FontHighlight]:Font(c);
        Text(c,0x17,r,0x2c,dy,f);
        if(Player(c)->resourceListFilter==0)TradeRow(c,r,row,dy,counts);
        else {
            CenterNum(c,c->prices[r].first,0xaf,dy);
            CenterNum(c,c->prices[r].second,0x113,dy);
            Text(c,0x36,Special(r)?0x31:r==10?0x2f:r==28?0x30:0x32,0x1a9,dy,Font(c));
        }
        start=Add(start,1);
        if(start>*c->resourceCount)break;
    }
    Border(c,0x18e,0x18c,200,24,*g->focus==1);
    o->centered(o->userData,0x36,Player(c)->resourceListFilter?0x2e:2,X(c,400),Y(c,0x192),200,g->fonts[FontNormal],0,*g->originX,*g->originY);
    Border(c,0x62,0x18c,200,24,*g->focus==2);
    o->centered(o->userData,0x36,0x1e,X(c,100),Y(c,0x192),200,g->fonts[FontNormal],0,*g->originX,*g->originY);
    c->finish(o->userData);
}
