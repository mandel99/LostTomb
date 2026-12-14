#include "ui/EmpireMapLive.h"
#include "assets/SpritePixelConversion.h"
#include "editor/EmpireEditorToolIds.h"
#include "ui/WindowIds.h"
#include "commerce/EmpireQueries.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static int16_t Word(const void *p,unsigned off){const uint8_t *b=(const uint8_t *)p+off;return (int16_t)((uint16_t)b[0]|((uint16_t)b[1]<<8));}
static int32_t Sx(const EmpireMapLive *c,int32_t x){return Add(Sub(x,*c->scrollX),*c->insetX);}
static int32_t Sy(const EmpireMapLive *c,int32_t y){return Add(Sub(y,*c->scrollY),*c->insetY);}
static const SpriteImageRecordContext *Img(const EmpireMapLive *c,int32_t id){return &c->images[id<*c->imageCount?id:0];}
static void Sprite(const EmpireMapLive *c,int32_t id,int32_t x,int32_t y){c->draw->sprite(c->draw->userData,id,x,y);}
static void Centered(const EmpireMapLive *c,int32_t name,int32_t x,int32_t y,uint16_t color){c->draw->centered(c->draw->userData,0xc4,name,x,y,90,*c->font,color,*c->g->originX,*c->g->originY);}
static void Number(const EmpireMapLive *c,int32_t value,int32_t x,int32_t y,uint16_t color){c->draw->number(c->draw->userData,value,0x40,c->suffix,x,y,*c->font,color,*c->g->originX,*c->g->originY);}
static int32_t ClampProgress(int32_t p){return p<0?0:p>100?100:p;}
static void Tick(int32_t *p){*p=Add(*p,1);if(*p>100)*p=0;}
static void DrawPath(const EmpireMapLive *c,const EmpireRouteRecord *r){
    if(r->pathLength<=0||!r->path)return;
    for(int32_t i=0;i<r->pathLength;i++){
        const uint8_t *p=(const uint8_t *)(uintptr_t)r->path+(size_t)i*6;
        Sprite(c,Add(*c->dots,1),Sx(c,Word(p,0)),Sy(c,Word(p,2)));
    }
}
static void PathPosition(const EmpireMapLive *c,const EmpireRouteRecord *r,int32_t progress,int32_t offset,int32_t *x,int32_t *y){
    int32_t len=r->pathLength;
    if(len<1){*x=*y=0;return;}
    int32_t i=Add(Mul(len,ClampProgress(progress))/100,offset);
    if(i>=len)i=len-1;
    const uint8_t *p=(const uint8_t *)(uintptr_t)r->path+(ptrdiff_t)i*6;
    *x=Sx(c,Word(p,0));*y=Sy(c,Word(p,2));
}
static void EventMarker(const EmpireMapLive *c,ScenarioEvent *e,int32_t image,int32_t x,int32_t y){
    Sprite(c,image,x,y);
    int32_t w=Img(c,image)->width,h=Img(c,image)->height;
    if(*c->markerCount<100){EmpireEventMarker *m=&c->markers[*c->markerCount];m->eventId=e->id;m->x=x;m->y=y;m->width=w;m->height=h;*c->markerCount=Add(*c->markerCount,1);}
}
void EmpireMapDrawLive(const EmpireMapLive *c){
    void *u=c->draw->userData;Tick(c->animation);c->dashBlink(u);
    *c->viewWidth=Sub(*c->displayWidth,Mul(*c->insetX,2));
    *c->viewHeight=Sub(Sub(*c->displayHeight,*c->insetBottom),*c->insetY);
    int32_t max=Sub(*c->contentWidth,*c->viewWidth);if(max<=*c->scrollX)*c->scrollX=Sub(max,1);
    max=Sub(*c->contentHeight,*c->viewHeight);if(max<=*c->scrollY)*c->scrollY=Sub(max,1);
    *c->drawScrollX=*c->scrollX;*c->drawScrollY=*c->scrollY;
    Sprite(c,*c->background,*c->insetX,*c->insetY);
    *c->clipRight=Sub(*c->displayWidth,*c->insetX);*c->clipLeft=*c->insetX;
    *c->clipTop=*c->insetY;*c->clipBottom=Sub(*c->displayHeight,*c->insetBottom);
    uint16_t nameColor=*c->pixelMode==SpritePixelModeRgb565?0x81c4:0x40e4,shadow=*c->pixelMode==SpritePixelModeRgb565?0xab0a:0x558a;
    for(int32_t i=0;i<200;i++){
        EmpireObjectRecord *o=&c->objects[i];if(!o->inUse)break;if(o->kind>=4)continue;
        int32_t x=Word(o,4),y=Word(o,6),id=o->imageId;
        if(o->kind==EmpireObjectLabel){Centered(c,o->nameId,Sx(c,x),Sy(c,y),0);Centered(c,o->nameId,Sub(Sx(c,x),1),Sub(Sy(c,y),1),shadow);continue;}
        if(o->kind==EmpireObjectInvasionPoint){if(*c->window==WindowWorldMap)continue;
            Number(c,o->invasionPathId,Sub(Sx(c,x),8),Sub(Sy(c,y),10),0);
            Number(c,o->invasionPathId,Sub(Sx(c,x),9),Sub(Sy(c,y),9),0xffff);
            Number(c,o->invasionYears,Add(Sx(c,x),16),Sub(Sy(c,y),10),0);
            Number(c,o->invasionYears,Add(Sx(c,x),15),Sub(Sy(c,y),9),0xf800);
        }
        Sprite(c,id,Sx(c,x),Sy(c,y));
        if(o->kind!=EmpireObjectCity||!id)continue;
        c->cityRouteProbe(u,i);
        int32_t width=c->textMeasure(u,*c->editorNames?0x15:0xc3,o->nameId,*c->font);
        int32_t lx,ly;uint8_t anchor=((const uint8_t *)o)[0x13];
        if(anchor==0){lx=Sub(Sx(c,x),width);ly=Add(Sy(c,y),Img(c,id)->height/2);}
        else if(anchor==1){lx=Add(Sx(c,x),Sub(Img(c,id)->width,width)/2);ly=Sub(Sy(c,y),10);}
        else if(anchor==2){lx=Add(Sx(c,x),Img(c,id)->width);ly=Add(Sy(c,y),Img(c,id)->height/2);}
        else{lx=Add(Sx(c,x),Sub(Img(c,id)->width,width)/2);ly=Add(Add(Sy(c,y),Img(c,id)->height),5);}
        c->draw->text(u,*c->editorNames?0x15:0xc3,o->nameId,lx,ly,*c->font,nameColor,*c->g->originX,*c->g->originY);
        if(o->cityType==EmpireCityPharaohTrade||o->cityType==EmpireCityEgyptianTrade||o->cityType==EmpireCityForeignTrade){
            int32_t base=*c->banner,bx=Add(Sx(c,x),Img(c,id)->width/2),by=Add(Sy(c,y),Img(c,id)->height);
            uint8_t frame=c->nextFrame(u,base,((uint8_t *)o)[2]);((uint8_t *)o)[2]=frame;
            int32_t bid=Add(base,frame);Sprite(c,bid,bx,Sub(by,Img(c,bid)->height));
        }
    }
    if(*c->window==WindowEditorEmpireMap){
        EmpireObjectRecord *o=&c->objects[*c->selectedObject];
        int32_t x=Word(o,*c->expanded?0x14:4),y=Word(o,*c->expanded?0x16:6);
        if(o->inUse){int32_t w=o->kind==EmpireObjectLabel?90:Add(Img(c,o->imageId)->width,8),h=o->kind==EmpireObjectLabel?20:Add(Img(c,o->imageId)->height,8);c->dashedRect(u,Sub(Sx(c,x),4),Sub(Sy(c,y),4),w,h);}
    }
    if(*c->window==WindowEditorEmpireMap){
        for(int32_t i=0;i<50;i++){
            EmpireRouteRecord *r=&c->routes[i];if(r->pointCount<2)r->inUse=0;if(!r->inUse)continue;
            if(i==*c->selectedRoute&&(*c->empireTool==EmpireEditorToolNewRoute||*c->empireTool==EmpireEditorToolRoutes)){
                if(r->pathLength>0&&r->path){DrawPath(c,r);for(int32_t j=0;j<r->pointCount;j++)Sprite(c,Add(*c->dots,2),Sx(c,Word(r->points,6u*j)),Sy(c,Word(r->points,6u*j+2)));}
                Tick(c->routeAnimation);int32_t x,y;PathPosition(c,r,*c->routeAnimation,0,&x,&y);Sprite(c,r->kind==EmpireRouteSea?*c->ship:*c->land,x,y);
            }else DrawPath(c,r);
        }
    }else{
        for(int32_t i=0;i<50;i++){EmpireRouteRecord *r=&c->routes[i];if(r->pointCount<2)r->inUse=0;if(r->inUse&&EmpireCityIsTradeRouteOpen(c->cities,(uint32_t)i))DrawPath(c,r);}
    }
    *c->markerCount=0;
    for(ScenarioEvent *e=c->nextInvasion(u,0,0);e;e=c->nextInvasion(u,e,0)){
        if(!c->eventRunning(u,e))continue;
        int32_t remaining=c->monthsRemaining(u,e),route=e->invasion.value; /* the invading army's empire route */if(route<0||route>=50)continue;
        EmpireRouteRecord *r=&c->routes[route];int32_t months=EmpireRouteTravelMonths(r);
        if(remaining>months||months<=0)continue;
        int32_t percent=Sub(100,Mul(remaining,100)/months);if(percent>100)percent=0;
        int32_t offset=Sub(*c->animation,50)/4;if(offset<0)offset=0;
        int32_t x,y;PathPosition(c,r,percent,offset,&x,&y);EventMarker(c,e,r->kind==EmpireRouteSea?*c->ship:*c->land,x,y);
    }
    for(ScenarioEvent *e=c->nextRequest(u,0);e;e=c->nextRequest(u,e)){
        int32_t route,percent,aux;uint8_t flag;
        if(e->itemRuntimeValue!=0x25||!c->requestProgress(u,e,&route,&percent,&flag,&aux)||route<0||route>=50)continue;
        int32_t x,y;PathPosition(c,&c->routes[route],percent,0,&x,&y);EventMarker(c,e,flag?*c->land:*c->ship,x,y);
    }
    *c->clipLeft=0;*c->clipRight=*c->g->screenWidth;*c->clipTop=0;*c->clipBottom=*c->g->screenHeight;
}
