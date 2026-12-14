#include "assets/ImageGroups.h"
#include "building/BuildingTypeIds.h"
#include "rendering/PyramidDraw.h"
#include "rendering/UpperSpriteDraw.h"
#include <stddef.h>

typedef struct PyramidDrawBuilding {
    uint8_t state,reserved[5];int16_t x,y;uint8_t reserved2[2];
    int32_t gridOffset;int16_t type,subtype;uint8_t reserved3[0x40];
    uint8_t sizeVariant,stage,blocks,layer,targetLayers,ramp1Height,
        ramp2Height,prepMask;
    int16_t rampX1,rampY1,rampX2,rampY2,workerId;
    uint8_t reserved4[2];uint32_t rampImageId,rampLinkBuildingId;
    int32_t rampLinkDrawX,rampLinkDrawY,rampLinkX,rampLinkY;
    uint8_t completionShown,reserved5[0x87];
} PyramidDrawBuilding;
typedef struct PyramidPoint {int32_t x,y;} PyramidPoint;

_Static_assert(sizeof(PyramidDrawBuilding)==0x108 &&
    offsetof(PyramidDrawBuilding,gridOffset)==0x0c &&
    offsetof(PyramidDrawBuilding,sizeVariant)==0x54 &&
    offsetof(PyramidDrawBuilding,rampImageId)==0x68 &&
    offsetof(PyramidDrawBuilding,rampLinkBuildingId)==0x6c &&
    offsetof(PyramidDrawBuilding,rampLinkY)==0x7c,
    "native pyramid draw record");

static const int32_t figureTiles[4]={0,1,228,229};
static const int32_t neighbours[4][3]={{458,2,456},{454,456,-2},
    {-458,-2,-456},{-454,-456,2}};
static const int32_t bentHeights[30]={0,90,0,0,0,0,0,90,135,180,0,0,0,90,180,225};
static const uint8_t mastabaDecor[40]={0,0,1,0,1,1,0,1,0,1,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1,1,1,1,1,1,1};
static const PyramidPoint rampShift[18]={{-16,36},{-20,18},{-16,0},{3,20},{-1,2},{-5,-15},{-8,10},{2,6},{-8,10},{-8,-10},{-47,3},{-43,-15},{-15,20},{-11,2},{-24,11},{-26,7},{6,11},{0,-10}};

static PyramidDrawBuilding *Building(PyramidDrawContext *c,int32_t id)
{return (PyramidDrawBuilding *)(void *)&c->buildings[id];}
static void Draw(PyramidDrawContext *c,int32_t image,int32_t x,int32_t y)
{(void)ImageDraw(c->draw,image,x,y);}
static void Upper(PyramidDrawContext *c,int32_t image,int32_t x,int32_t y)
{UpperSpriteDrawContext top={c->draw->images,c->draw->imagePixels,*c->draw->imageCount,c->draw->clip,c->draw->surfacePixels,c->draw->pitchBytes,*c->draw->tint,&c->draw->state->source.pixels};(void)ImageDrawIsometricTop(&top,image,x,y);}
static int32_t Shape(const PyramidDrawContext *c,
    const PyramidDrawBuilding *b,uint8_t size)
{return c->layout->regular[size][b->subtype].shape;}
static int32_t RampVariant(uint8_t height)
{switch(height%6u){case 2:return 1;case 4:return 2;case 5:return 3;default:return 0;}}
static void Ramps(PyramidDrawContext *c,
    const PyramidDrawBuilding *b,uint8_t size,int32_t x,int32_t y)
{
    if(!b->rampImageId)return;int32_t first=0,second=0;
    if(*c->style==3){if(Shape(c,b,size)<4){first=RampVariant(b->ramp1Height);second=RampVariant(b->ramp2Height);}else{first=((int32_t)b->ramp1Height-1)%3;second=((int32_t)b->ramp2Height-1)%3;}}
    if(b->ramp1Height){int32_t image=(int32_t)b->rampImageId+first,dx=0,dy=0;if(*c->style==3){int32_t i=image-(int32_t)c->groups[ImageGroupPyramidBricks].firstImage-109;dx=rampShift[i].x;dy=rampShift[i].y;}Draw(c,image,b->rampX1+dx+x,b->rampY1+dy+y);}
    if(b->ramp2Height){int32_t image=(int32_t)b->rampImageId+second,dx=0,dy=0;if(*c->style==3){int32_t i=image-(int32_t)c->groups[ImageGroupPyramidBricks].firstImage-109;dx=rampShift[i].x;dy=rampShift[i].y;}Draw(c,image,b->rampX2+dx+x,b->rampY2+dy+y);}
}
static void Walkers(PyramidDrawContext *c,
    const PyramidDrawBuilding *b,int32_t x,int32_t y,int32_t mode,
    int32_t *lastTile)
{
    for(int32_t i=0;i<4;++i){int32_t tile=b->gridOffset+figureTiles[i];if(lastTile)*lastTile=tile;for(int32_t id=c->walkerIds[tile];id>0;id=c->walker->walkers[id].nextWalkerIdOnSameTile){int32_t work=c->walker->walkers[id].pyramidWalkMode;if((mode==0&&work==3)||(mode==1&&work!=0)||(mode==2&&work>0&&work!=3))CityDrawWalker(c->walker,id,x,y,0);}}
}

void PyramidDrawPart(PyramidDrawContext *c,int32_t image,
    int32_t x,int32_t y,int32_t id)
{
    PyramidDrawBuilding *b=Building(c,id);uint8_t size=b->sizeVariant;
    int32_t height=*c->style==1?bentHeights[b->layer+size*6]:b->layer*90;
    int32_t px=x,py=y,lastTile=0,deferred=0,walkersDrawn=0;
    if(b->stage<2&&(b->stage||b->layer||b->blocks||*c->style==5||b->subtype<4)){
        px=*c->tileHalfWidth+1+x;py=y-*c->tileHalfHeight-height;
    }
    if(b->ramp1Height>=7 && ((*c->style!=3&&b->ramp1Height%6u==1)||
        (*c->style==3&&((int32_t)b->ramp1Height-1)%6<3))){
        int32_t kind=Shape(c,b,size),turn=(int32_t)*c->orientation/2,view=kind;
        if(kind<4){view=kind+turn;if(view>3)view-=4;}else if(kind<8){view=kind+turn;if(view>7)view-=4;}
        if((*c->style==3&&view!=0&&view!=4&&view!=7)||(*c->style!=3&&(view==5||view==6))){
            int32_t neighbour=c->buildingIds[b->gridOffset+neighbours[turn][view==2?0:1]];
            if(neighbour && Building(c,neighbour)->type==Pyramid){PyramidDrawBuilding *n=Building(c,neighbour);n->rampLinkBuildingId=(uint32_t)id;n->rampLinkDrawX=px;n->rampLinkDrawY=py;n->rampLinkX=x;n->rampLinkY=y;deferred=1;}
        }
    }
    int32_t linked=(int32_t)b->rampLinkBuildingId;
    if(!deferred&&!b->rampImageId&&!linked){Walkers(c,b,x,y,0,&lastTile);walkersDrawn=1;}
    if(height){if(*c->style==5&&size>1&&mastabaDecor[b->subtype]&&b->layer){int32_t decor=(int32_t)c->groups[ImageGroupPyramidBricks].firstImage+101+(c->random[lastTile]&1u)*6;Draw(c,decor,px,py+height);Upper(c,decor,px,py+height);}Draw(c,image,px,py);}
    Upper(c,image,px,py);
    if(linked){PyramidDrawBuilding *other=Building(c,linked);Ramps(c,other,size,b->rampLinkDrawX,b->rampLinkDrawY);Walkers(c,other,b->rampLinkX,b->rampLinkY,1,0);}
    if(deferred)return;Ramps(c,b,size,px,py);if(!walkersDrawn)Walkers(c,b,x,y,0,0);Walkers(c,b,x,y,2,0);
}
