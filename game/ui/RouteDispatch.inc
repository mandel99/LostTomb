/* State 15, 004D9CB5..004DBE56. Fixed-width native route records; path
 * address relocation is confined to the adapters. Native indices are assumed. */
_Static_assert(sizeof(EmpireRouteRecord)==324,"route stride");
_Static_assert(sizeof(EmpireObjectRecord)==98,"object stride");
_Static_assert(sizeof(SpriteImageRecordContext)==64,"image stride");
static int32_t ReadS16(const uint8_t *p){return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static void WriteS16(uint8_t *p,int32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)((uint32_t)v>>8);}
static bool InRect(int32_t x,int32_t y,int32_t l,int32_t t,int32_t r,int32_t b){return x>=l&&x<=r&&y>=t&&y<=b;}
static bool RouteInside(const InputDispatchPartialContext *c){return *c->mouseX>=*c->empireInsetX&&*c->mouseX<Sub(*c->empireWidth,Mul(*c->empireInsetX,2))&&*c->mouseY>=*c->empireInsetY&&*c->mouseY<Sub(Sub(*c->empireHeight,*c->empireBottomInset),*c->empireInsetY);}
static EmpireRouteRecord *ActiveRoute(const InputDispatchPartialContext *c){return &c->routes[*c->routeSelected];}
static void RouteSetPoint(EmpireRouteRecord *r,int32_t i,int32_t x,int32_t y){WriteS16(r->points+6*i,x);WriteS16(r->points+6*i+2,y);}
static void RouteInsertPoint(EmpireRouteRecord *r,int32_t i,int32_t x,int32_t y){
    for(int j=r->pointCount;j>i;--j)for(int k=0;k<6;++k)r->points[6*j+k]=r->points[6*(j-1)+k];
    RouteSetPoint(r,i,x,y);++r->pointCount;
}
static int32_t RouteHitLocal(const InputDispatchPartialContext *c,EmpireRouteRecord *r,int32_t x,int32_t y,bool *control){
    int32_t l=Sub(x,8),t=Sub(y,8),rr=Add(x,8),b=Add(y,8);
    for(int i=0;i<r->pointCount;++i)if(InRect(ReadS16(r->points+6*i),ReadS16(r->points+6*i+2),l,t,rr,b)){*control=true;return i;}
    *control=false;
    if(r->pathLength>0){uint8_t *p=c->ops->routeSamples(c->ops->user,r->path);for(int i=0;i<r->pathLength;++i,p+=6)if(InRect(ReadS16(p),ReadS16(p+2),l,t,rr,b))return p[4];}
    return -1;
}
/* 004DA05A etc. Native grows capacity by 50 and uses float spills for length
 * and unit vectors, then truncates each interpolated coordinate via __ftol.
 * Double arithmetic exactly represents the products of the bounded integers
 * and binary32 directions here. Only the logical result, not x87 flags, is kept. */
static bool RouteRebuild(const InputDispatchPartialContext *c,EmpireRouteRecord *r){
    int32_t estimate=0;
    for(int i=1;i<r->pointCount;++i){const uint8_t *p=r->points+6*(i-1);int32_t dx=ReadS16(p+6)-ReadS16(p),dy=ReadS16(p+8)-ReadS16(p+2);if(dx<0)dx=-dx;if(dy<0)dy=-dy;estimate+=1+(dx>dy?dx:dy);}
    const InputDispatchOps *o=c->ops;void *u=o->user;
    if(estimate>r->pathCapacity&&r->pathCapacity<estimate+50){if(r->path){o->routeFree(u,r->path);r->path=0;}r->path=o->routeAllocate(u,(uint32_t)(estimate+50)*6u);r->pathCapacity=estimate+50;}
    r->pathLength=estimate;int32_t count=0;
    for(int i=1;i<r->pointCount;++i){
        if(count>r->pathLength)return false;
        const uint8_t *p=r->points+6*(i-1);int32_t x=ReadS16(p),y=ReadS16(p+2),dx=ReadS16(p+6)-x,dy=ReadS16(p+8)-y;
        float length=(float)sqrt((double)dx*dx+(double)dy*dy);
        if(length==0||!r->step)continue;
        float nx=(float)((double)dx/length),ny=(float)((double)dy/length);
        for(int32_t d=0;(double)d<=length;d+=r->step){
            uint8_t *q=o->routeSamples(u,r->path)+6*count++;
            WriteS16(q,(int32_t)((double)d*nx+x));WriteS16(q+2,(int32_t)((double)d*ny+y));q[4]=(uint8_t)(i-1);
        }
    }
    r->pathLength=count;return true;
}
/* Four inlined copies of 407F90 in mode 15: last overlapping city wins. */
static void RouteEndpoints(const InputDispatchPartialContext *c,EmpireRouteRecord *r){
    r->firstObject=-1;r->lastObject=-1;if(!r->pointCount)return;
    int32_t x1=ReadS16(r->points),y1=ReadS16(r->points+2),x2=ReadS16(r->points+6*(r->pointCount-1)),y2=ReadS16(r->points+6*(r->pointCount-1)+2);
    for(int i=0;i<EmpireObjectCount;++i){const EmpireObjectRecord *b=&c->empireObjects[i];if(!b->inUse||b->kind!=1)continue;
        const uint8_t *p=(const uint8_t *)b;int32_t x=ReadS16(p+4),y=ReadS16(p+6);unsigned image=b->imageId;if((int32_t)image>=*c->routeImageCount)image=0;
        const SpriteImageRecordContext *im=&c->routeImages[image];
        if(InRect(x1,y1,x,y,x+im->width,y+im->height))r->firstObject=(int16_t)i;
        if(InRect(x2,y2,x,y,x+im->width,y+im->height))r->lastObject=(int16_t)i;
    }
}
static void RouteRedrawCompare(const InputDispatchPartialContext *c,int32_t a,int32_t b,bool viaCalls){
    const InputDispatchOps *o=c->ops;void *u=o->user;EmpireRouteRecord *r=ActiveRoute(c);
    int32_t first=viaCalls?o->routeStartCity(u,r):r->firstObject;
    if(first!=a){*c->redraw=1;return;}
    r=ActiveRoute(c);if((viaCalls?o->routeEndCity(u,r):r->lastObject)!=b)*c->redraw=1;
}
static int RouteButtons(const InputDispatchPartialContext *c,int slot,int count){return c->ops->buttons(c->ops->user,223,Add(*c->height,-114),c->routeControls[slot],count);}
static void RouteEditDispatch(const InputDispatchPartialContext *c,int32_t mouseX,int32_t mouseY){
    const InputDispatchOps *o=c->ops;void *u=o->user;
    int32_t x=Add(Sub(*c->routeScrollX,*c->empireInsetX),mouseX),y=Add(Sub(*c->routeScrollY,*c->empireInsetY),mouseY);
    EmpireRouteRecord *r=ActiveRoute(c);int32_t first=r->firstObject,last=r->lastObject;
    o->empireHitRefresh(u);o->empireImageRefresh(u);o->empireScroll(u,CameraScrollDirection(c->cameraInput));
    if(Generic(c,c->routeControls[0],8,0,0,c->height,15,-116))return;
    if(!*c->focusId){if(Generic(c,c->routeControls[1],1,0,0,c->height,223,-114))return;if(*c->focusId==1)*c->focusId=10;}
    int mode=*c->empireEditMode;
    if(mode==15){
        if(RouteButtons(c,2,4))return;
        r=ActiveRoute(c);first=r->firstObject;last=r->lastObject;
        if(*c->left03){
            bool control;int i=RouteHitLocal(c,r,x,y,&control);*c->routeDrag=i;
            if(i>=0){
                if(!control){if(r->pointCount<50){int k=i+1;RouteInsertPoint(r,k,x,y);if(RouteRebuild(c,r)){RouteEndpoints(c,r);*c->routeDrag=k;}else *c->routeDrag=-1;}else *c->routeDrag=-1;}
                else if(RouteInside(c)&&i<r->pointCount){RouteSetPoint(r,i,x,y);if(RouteRebuild(c,r))RouteEndpoints(c,r);}
                *c->routeDirty=0;
            }else{
                for(int j=0;j<50;++j){int k=RouteHitLocal(c,&c->routes[j],x,y,&control);*c->routeDrag=k;if(k>=0){*c->routeDrag=-1;*c->routeSelected=j;*c->redraw=1;break;}}
            }
        }else if(*c->left04){
            int i=*c->routeDrag;
            if(i>=0){if(RouteInside(c)&&i<r->pointCount){RouteSetPoint(r,i,x,y);if(RouteRebuild(c,r))RouteEndpoints(c,r);}*c->routeDirty=0;}
            *c->routeDrag=-1;
        }else if(*c->left00){
            int i=*c->routeDrag;if(i>=0){if(RouteInside(c)&&i<r->pointCount){RouteSetPoint(r,i,x,y);if(RouteRebuild(c,r))RouteEndpoints(c,r);}*c->routeDirty=0;}
        }else if(*c->rightF8){
            uint8_t on=0;int i=o->routeHit(u,r,x,y,&on);if(i>=0&&on){o->routeRemove(u,ActiveRoute(c),i);if(o->routeLast(u,ActiveRoute(c))<=0){o->routeEnable(u,ActiveRoute(c),0);o->routeClear(u,ActiveRoute(c));*c->routeDirty=0;}}
        }
        RouteRedrawCompare(c,first,last,true);return;
    }
    if(mode==14){
        r=ActiveRoute(c);int i=(int)r->pointCount-1;
        if(*c->left04){
            if(i<0){if(!RouteInside(c))return;r->inUse=1;r=ActiveRoute(c);if(r->pointCount<50){RouteInsertPoint(r,r->pointCount,x,y);if(RouteRebuild(c,r))o->routeBindCities(u,r);}}
            else if(RouteInside(c)&&i<r->pointCount){RouteSetPoint(r,i,x,y);if(RouteRebuild(c,r))o->routeBindCities(u,r);}
            r=ActiveRoute(c);if(r->pointCount<50){RouteInsertPoint(r,r->pointCount,x,y);if(RouteRebuild(c,r))o->routeBindCities(u,r);}
        }else if(*c->rightF8){*c->empireEditMode=15;RouteRedrawCompare(c,first,last,false);return;}
        else if(RouteInside(c)&&i>=0&&i<r->pointCount){RouteSetPoint(r,i,x,y);if(RouteRebuild(c,r))o->routeBindCities(u,r);}
        *c->routeDirty=0;RouteRedrawCompare(c,first,last,false);return;
    }
    if(mode==1){
        if(!*c->empireEditAddKind&&o->squareButtons(u,223,Add(*c->height,-114),c->routeSquare,5))return;
        if(RouteButtons(c,3,3))return;
        o->objectEditPrepare(u,*c->empireEditFilter,0);int i=o->objectEditPick(u);if(i){*c->empireEditMode=2;*c->empireEditObject=i-1;*c->empireEditImage=c->empireObjects[i-1].imageId;}return;
    }
    if(mode==2){
        if(*c->empireEditDelay>0){--*c->empireEditDelay;return;}
        if(c->empireObjects[*c->empireEditObject].kind==0&&o->squareButtons(u,223,Add(*c->height,-114),c->routeSquare,5))return;
        int i=*c->empireEditObject;const EmpireObjectRecord *b=&c->empireObjects[i];
        if(b->kind==1){if(RouteButtons(c,4,6))return;if(b->cityType==0){if(RouteButtons(c,5,14))return;}else if(RouteButtons(c,6,16))return;o->objectTradeUpdate(u,i);o->objectTradeRefresh1(u);o->objectTradeRefresh2(u);}
        else if(b->kind==3){if(RouteButtons(c,7,2))return;}
        else if(b->kind==2){if(o->buttons(u,223,Add(*c->height,-114),c->routeType2,1))return;}
        o->objectEditPrepare(u,*c->empireEditObject,1);i=o->objectEditPick(u);if(i){*c->empireEditObject=i-1;*c->empireEditImage=c->empireObjects[i-1].imageId;}return;
    }
    if(mode==4)(void)RouteButtons(c,1,1);
}
