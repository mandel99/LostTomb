#include "rendering/WalkerDraw.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
#include "map/OrientationIds.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(FormationDrawRecord)==0x90,"native formation record");
_Static_assert(offsetof(FormationDrawRecord,experience)==0x7a &&
    offsetof(FormationDrawRecord,requestEventId)==0x82 &&
    offsetof(FormationDrawRecord,shipWalkerId)==0x84,"native formation draw fields");
_Static_assert(offsetof(WalkerQueryRecord,progressOnTile)==0x39 &&
    offsetof(WalkerQueryRecord,isOnRoad)==0x41 &&
    offsetof(WalkerQueryRecord,crossCountryX)==0x4a &&
    offsetof(WalkerQueryRecord,formationIndex)==0x60 &&
    offsetof(WalkerQueryRecord,cartOffsetX)==0x6c &&
    offsetof(WalkerQueryRecord,currentHeight)==0x78 &&
    offsetof(WalkerQueryRecord,pyramidWalkMode)==0x120,"native walker draw fields");

enum { DirectionCount=8,ProgressSteps=16,CrossTile=15,PixelX=2,BaseY=10,
    TallBaseY=12,RoadRaiseY=5,CartRaiseY=10,MissileShadowY=10,SailRaiseY=24 };

static const int8_t progressX[128]={
 2,4,6,8,10,12,14,16,-12,-10,-8,-6,-4,-2,0,0,4,8,12,16,20,24,28,32,-24,-20,-16,-12,-8,-4,0,0,
 2,4,6,8,10,12,14,16,-12,-10,-8,-6,-4,-2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
 -2,-4,-6,-8,-10,-12,-14,-16,12,10,8,6,4,2,0,0,-4,-8,-12,-16,-20,-24,-28,-32,24,20,16,12,8,4,0,0,
 -2,-4,-6,-8,-10,-12,-14,-16,12,10,8,6,4,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const int8_t progressY[128]={
 -1,-2,-3,-4,-5,-6,-7,-8,6,5,4,3,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
 1,2,3,4,5,6,7,8,-6,-5,-4,-3,-2,-1,0,0,2,4,6,8,10,12,14,16,-12,-10,-8,-6,-4,-2,0,0,
 1,2,3,4,5,6,7,8,-6,-5,-4,-3,-2,-1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
 -1,-2,-3,-4,-5,-6,-7,-8,6,5,4,3,2,1,0,0,-2,-4,-6,-8,-10,-12,-14,-16,12,10,8,6,4,2,0,0};

static int Tall(uint8_t t)
{switch(t){case Immigrant:case Archer:case Infantry:case Charioteer:case EnemyArcher:case EnemyInfantry:case EnemyChariot:case EgyptianInfantry:case EgyptianArcher:case EgyptianChariot:case Crocodile:case Hyena:case Hippo:case BedouinInfantry:case Asp:case Lion:case Scorpion:case Frog:case Mummy:return 1;default:return 0;}}
static int FlagNumber(uint8_t f)
{if(f>=4&&f<=12)return f-3;if(f>=14&&f<=21)return f-13;if(f>=22&&f<=25)return f-21;if(f>=26&&f<=29)return f-25;if(f>=30&&f<=32)return f-29;if(f>=50&&f<=65)return f-49;return 0;}
static const SpriteImageRecordContext *Image(const WalkerDrawContext *c,int32_t id)
{return SpriteImageRecord(c->draw->images,*c->draw->imageCount,id);}
static void Draw(WalkerDrawContext *c,int32_t id,int32_t x,int32_t y)
{(void)ImageDraw(c->draw,id,x,y);}

void CityDrawWalker(WalkerDrawContext *c,int32_t id,int32_t x,int32_t y,uint32_t selection)
{
 const WalkerQueryRecord *f=&c->walkers[id];int32_t cart=f->cartImageId,px=PixelX;
 int32_t py=Tall(f->type)?TallBaseY+(f->isOnRoad?RoadRaiseY:0):BaseY;
 int32_t direction=(int8_t)f->direction;if(direction>=DirectionCount){direction=(int8_t)f->previousDirection;if(direction>=DirectionCount)direction=WalkerDirectionTop;}
 /* The native keeps the image direction in its shared cell 0x00E94E00
    (0x00438ECE, 0x00438ED8), which the walker image code reads. */
 direction-=(int32_t)*c->orientation;*c->imageDirection=direction;
 if(direction<0){direction+=DirectionCount;*c->imageDirection=direction;}
 if(*c->skipDraw==1)return;
 if(!f->useCrossCountry){
  if(f->pyramidWalkMode<1){int32_t step=direction*ProgressSteps+f->progressOnTile;px+=progressX[step];py+=progressY[step]-f->currentHeight;}
  else c->operations->pyramidWalkerOffset(c->operations->userData,id,&x,&y);
 }else{
  int32_t cx=f->crossCountryX%CrossTile,cy=f->crossCountryY%CrossTile,orientation=(int32_t)*c->orientation;
  if(orientation==OrientationTop){px+=2*(cx-cy);py+=cx+cy;}else if(orientation==OrientationRight){px+=2*(cx+cy);py-=cx-cy;}
  else if(orientation==OrientationBottom){px-=2*(cx-cy);py-=cx+cy;}else if(orientation==OrientationLeft){px-=2*(cx+cy);py+=cx-cy;}
  py-=f->missileDamage;
  if(f->type==Javelin && c->walkers[f->buildingId].type==Ballista)py-=18+c->walkers[f->buildingId].currentHeight;
 }
 py+=*c->tileHalfHeight;px+=*c->tileHalfWidth;
 int32_t cartX=px-PixelX-Image(c,cart)->spriteOffsetX;
 int32_t cartY=py-CartRaiseY-Image(c,cart)->spriteOffsetY;
 px-=Image(c,f->imageId)->spriteOffsetX;py-=Image(c,f->imageId)->spriteOffsetY;
 if(selection){if(selection==9999){if(!WalkerMatchesOverlay(c->overlay,id))return;}else{if((uint32_t)id!=selection)return;*c->selectedX=px+x;*c->selectedY=py+y;}}
 int32_t fx=px+x,fy=py+y;if(!cart){Draw(c,f->imageId,fx,fy);return;}
 switch(f->type){
 case DeliveryMan:case Docker:case Warehouseman:{int32_t facing=(int8_t)f->direction+(int32_t)*c->orientation;if(facing>=8)facing-=8;int32_t cx=f->cartOffsetX+cartX+x,cy=f->cartOffsetY+cartY+y;if(facing==WalkerDirectionBottomRight){Draw(c,f->imageId,fx,fy);Draw(c,cart,cx,cy);}else{Draw(c,cart,cx,cy);Draw(c,f->imageId,fx,fy);}return;}
 case Immigrant:case Emigrant:case Frog:case NativeTrader:case Charioteer:case EgyptianChariot:case EnemyChariot:{int32_t cx=f->cartOffsetX+fx,cy=f->cartOffsetY+fy;if(f->cartOffsetY>=0){Draw(c,f->imageId,fx,fy);Draw(c,cart,cx,cy);}else{Draw(c,cart,cx,cy);Draw(c,f->imageId,fx,fy);}return;}
 case StandardBearer:{const FormationDrawRecord *formation=&c->formations[f->formationIndex];if(formation->requestEventId>=0)return;int32_t icon=formation->legionId+(int32_t)c->groups[396].firstImage;if(formation->shipWalkerId){Draw(c,icon,fx,fy-Image(c,cart)->height);return;}Draw(c,f->imageId,fx,fy);Draw(c,(int32_t)c->groups[493].firstImage-(formation->experience+3)/5+20,fx,fy);Draw(c,cart,fx,fy-Image(c,cart)->height);Draw(c,icon,fx,fy-Image(c,icon)->height-Image(c,cart)->height);return;}
 case MapFlag:{if(f->x<0||f->y<0)return;if(f->animationFrame&1)--fy;Draw(c,f->imageId,fx,fy);Draw(c,cart,fx,fy-Image(c,cart)->height);int32_t n=FlagNumber(f->resourceId);if(n)c->operations->drawNumber(c->operations->userData,n,32," ",fx+9,fy+14,0x6b,0);return;}
 case HunterSpear:case Javelin:case Spear:Draw(c,cart,fx,fy+MissileShadowY);Draw(c,f->imageId,fx,fy);return;
 case Transport:case Warship:Draw(c,f->imageId,fx,fy);Draw(c,cart,f->cartOffsetX+cartX+x,f->cartOffsetY+cartY-SailRaiseY+y);return;
 default:Draw(c,f->imageId,fx,fy);return;
 }
}
