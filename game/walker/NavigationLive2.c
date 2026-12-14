#include "walker/NavigationLive2.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include "map/TerrainQueries.h"
#include "core/PercentageAdjust.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
_Static_assert(sizeof(WalkerQueryRecord)==0x184 && sizeof(BuildingTypeRecord)==0x108,"native records");
static uint8_t *Bytes(void *p){return (uint8_t *)p;}
static int32_t Get32(const uint8_t *p){return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));}
static void Put32(uint8_t *p,int32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)((uint32_t)v>>(8*i));}
static int16_t Get16(const uint8_t *p){return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static void Turn(uint8_t *p){*p=(uint8_t)(*p+2);if(*p>6)*p=0;}
static int32_t Probe(WalkerNavigationLive2 *c,BuildingTypeRecord *b,uint8_t dir,int32_t n){
    int32_t x=b->x,y=b->y;
    switch(dir){case WalkerDirectionTop:y-=n;break;case WalkerDirectionRight:x+=n;break;case WalkerDirectionBottom:y+=n;break;case WalkerDirectionLeft:x-=n;break;default:break;}
    if(x<0)x=0;
    if(y<0)y=0;
    if(x>=*c->width)x=*c->width-1;
    if(y>=*c->height)y=*c->height-1;
    return MapFindUnmarkedTileWithinRadius(c->marks,*c->origin,*c->width,*c->height,x,y,1,6,c->resultTile,c->resultX,c->resultY);
}
int32_t WalkerFindRoamTile(WalkerNavigationLive2 *c,int32_t id){
    BuildingTypeRecord *b=&c->buildings[c->walkers[id].buildingId];
    uint8_t *dir=Bytes(b)+0x34;
    if(Probe(c,b,*dir,8)){Turn(dir);return 1;}
    for(int i=0;i<4;i++){uint8_t old=*dir;Turn(dir);if(Probe(c,b,old,3))return 1;}
    return 0;
}
static int32_t Delta(int32_t a,int32_t b){return a>b?(int32_t)((uint32_t)a-(uint32_t)b):(int32_t)((uint32_t)b-(uint32_t)a);}
int32_t WalkerFindNearestEnemyCandidate(WalkerNavigationLive2 *c,int32_t x,int32_t y,int32_t radius,int32_t id){
    int32_t group=c->walkers[id].formationId60,best=0;
    *c->bestDistance=10000;
    for(int32_t i=1;i<2000;i++){
        WalkerQueryRecord *w=&c->walkers[i];
        if(w->state!=WalkerStateAlive||w->actionState==WalkerActionDying)continue;
        uint8_t t=w->type;
        if(!((t>=0x2b&&t<=KingdomSoldier)||t==BedouinInfantry||(uint8_t)WalkerTypeIsDangerousAnimal(t))&&!(w->type==IndigenousNative&&w->actionState==IndigenousNativeActionGoingToAlert))continue;
        int32_t dx=Delta(x,w->x),dy=Delta(y,w->y);*c->distanceX=dx;*c->distanceY=dy;
        int32_t d=dx>=dy?dx:dy;
        int32_t target=Get32(c->formationTargets+group*0x90);
        if(target>0&&w->formationId60!=target)continue; /* native type pointer +0x56 = record +0x60 */
        if(d>radius)continue;
        if(Get16(Bytes(w)+0x84)!=0)d=(int32_t)((uint32_t)d*2u);
        if(d<*c->bestDistance){*c->bestDistance=d;best=i;}
    }
    return best;
}
static int32_t Tick(WalkerQueryRecord *w){int32_t n=(int32_t)((uint32_t)Get32(Bytes(w)+0x138)+1u);Put32(Bytes(w)+0x138,n);return n;}
void WalkerUpdateBoatSpeed(WalkerNavigationLive2 *c,int32_t id,int32_t timed){
    WalkerQueryRecord *w=&c->walkers[id];
    if(w->x==w->destinationX&&w->y==w->destinationY&&w->direction==WalkerDirectionArrived)return;
    switch(w->transportState154){
    case 0:{
        if(timed){
            if(Tick(w)>=c->models[w->type].activeMoveCallLimit){Put32(Bytes(w)+0x138,0);w->transportState154=2;return;}
            if(w->previousDirection!=w->direction)w->combatActionCounter134=0;
            if(w->x!=w->shipLandingX||w->y!=w->shipLandingY){w->shipLandingX=w->x;w->shipLandingY=w->y;w->combatActionCounter134=(int32_t)((uint32_t)w->combatActionCounter134+1u);}
            if(w->combatActionCounter134>=c->models[w->type].fastRunTileLimit){c->move(c->userData,id,c->models[w->type].speed);return;}
        }
        int32_t speed=(int32_t)((uint32_t)c->models[w->type].speed*2u);c->move(c->userData,id,speed>=18?18:speed);return;}
    case 1:
        c->move(c->userData,id,AdjustByPercentage(c->models[w->type].speed,40));
        if(Tick(w)>=200){Put32(Bytes(w)+0x138,0);w->transportState154=0;}return;
    case 2:if(Tick(w)>=200){Put32(Bytes(w)+0x138,0);w->transportState154=1;}return;
    default:return;
    }
}
