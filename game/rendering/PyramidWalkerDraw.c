#include "rendering/PyramidWalkerDraw.h"
#include "map/OrientationIds.h"

static void Project(const PyramidWalkerDrawContext *c,
    int32_t x,int32_t y,int32_t *px,int32_t *py)
{CityViewTileToPixel(c->view,c->projection,c->bounds,x,y,px,py);}
static void Anchor(const PyramidWalkerDrawContext *c,int32_t id,
    int32_t *x,int32_t *y)
{
    const BuildingTypeRecord *b=&c->buildings[id];*x=b->x;*y=b->y;
    switch(*c->anchorOrientation){case OrientationTop:++*y;break;case OrientationBottom:++*x;break;case OrientationLeft:++*x;++*y;break;default:break;}
}
static void Part(const PyramidWalkerDrawContext *c,int32_t id,
    int32_t height,int32_t *x,int32_t *y)
{MonumentPartCoordinates(c->buildings,id,height,(int32_t)*c->pyramidStyle,c->view->viewport->tileHalfWidth,c->view->viewport->tileHalfHeight,c->projection->orientation,c->tables,x,y);}

/* Complete native 004F0D30 interpolation between pyramid work positions. */
void PyramidWalkerPixelOffset(PyramidWalkerDrawContext *c,
    int32_t id,int32_t *outX,int32_t *outY)
{
    const WalkerQueryRecord *f=&c->walkers[id];
    int32_t previous=f->crossCountryX,previousHeight=f->crossCountryY;
    int32_t target=f->monumentToBuilding,height=f->monumentToPosition;
    int32_t ax,ay;
    if(previous==0||previous==target){const BuildingTypeRecord *main=&c->buildings[target-c->buildings[target].subtype];Project(c,main->roadAccessX,main->roadAccessY,&ax,&ay);}
    else{int32_t tx,ty,px,py;Part(c,previous,previousHeight,&ax,&ay);Anchor(c,previous,&tx,&ty);Project(c,tx,ty,&px,&py);ax+=px;ay+=py;}
    int32_t tx,ty,ox,oy,px,py;Anchor(c,target,&tx,&ty);Part(c,target,height,&ox,&oy);Project(c,tx,ty,&px,&py);
    int32_t bx=ox+px,by=oy+py,progress=f->monumentTravelProgress,total=f->monumentTravelLength;
    if(progress<total){*outX=((bx-ax)*progress)/total+ax;*outY=((by-ay)*progress)/total+ay;}else{*outX=bx;*outY=by;}
}
