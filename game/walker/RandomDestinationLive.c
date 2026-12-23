#include "walker/WalkerMotionIds.h"
#include "walker/RandomDestinationLive.h"
#include "walker/WalkerActionIds.h"
#include "map/TerrainFlags.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
_Static_assert(offsetof(WalkerRecord,framesPerImage)==0x144 && offsetof(WalkerRecord,frameTick)==0x148,"walker fields");
static void AdvanceRandomPair(const RandomGeneratorContext *c) {
    RandomGeneratorValues *r=c->values;
    c->pool[*c->poolIndex]=r->random1_7Bit;
    int32_t next=(int32_t)((uint32_t)*c->poolIndex+1u);
    *c->poolIndex=next>=100?0:next;
    uint32_t a=r->seed1,b=r->seed2;
    for(int i=0;i<31;i++) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    r->seed1=a;r->seed2=b;
    r->random1_3Bit=a&7;r->random2_15Bit=b&0x7fff;r->random2_3Bit=b&7;
    r->random1_15Bit=a&0x7fff;r->random1_7Bit=a&127;r->random2_7Bit=b&127;
}
uint32_t WalkerRandomDestinationLive(const RandomDestinationContext *c,int32_t id,uint32_t action) {
    WalkerRecord *w=&c->walkers[id];
    RandomGeneratorValues *r=c->random.values;
    w->actionState=(uint8_t)action;
    if(action==HerdAnimalActionGrazingAlt) w->framesPerImage=11;
    AdvanceRandomPair(&c->random);
    uint32_t a=r->seed1;
    uint32_t result = 0; /* every path assigns it; silences C4701 */
    if(action!=HerdAnimalActionGrazingAlt) {
        result=r->random1_15Bit/100;
        w->waitTicks=(int16_t)(r->random1_15Bit%100+250);
        w->framesPerImage=12;
    } else {
        /* Original EXE tables 005E4E80 / 005E4EA0. */
        static const int32_t offsets[8]={-228,-227,1,229,228,227,-1,-229};
        static const int16_t dx[8]={0,1,1,1,0,-1,-1,-1},dy[8]={-1,-1,0,1,1,1,0,-1};
        unsigned dir=a&7,i;
        for(i=0;i<8;i++,dir=(dir+1)&7) {
            uint32_t terrain=c->terrain[w->gridOffset+offsets[dir]];
            if((terrain&TerrainFlagWater)&&!(terrain&TerrainFlagOutsideMap)) {
                w->destinationX=(int16_t)(w->x+dx[dir]);w->destinationY=(int16_t)(w->y+dy[dir]);
                result=(uint16_t)w->destinationY;break;
            }
        }
        if(i==8) {
            int32_t x=id,y=(int32_t)action;
            int32_t found=MapRingActorSearch(c->search,w->x,w->y,0,0,TerrainFlagWater,&x,&y,5,id);
            if(!found) {w->destinationX=w->x;w->destinationY=w->y;result=(uint16_t)w->x;}
            else {w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;result=((uint32_t)found&0xffff0000u)|(uint16_t)y;}
        }
    }
    w->frameTick=0;return result;
}
#include "walker/CrossCountrySetup.h"
#include "walker/WalkerStateIds.h"
void FloodSpawnEffectsLive(const FloodEffectsContext *c,int32_t x,int32_t y,int32_t generate) {
    if(!*c->suppressed) {
        for(int i=0;i<8;i++) {
            int32_t sx=c->spawnX[i];
            if(sx<=0) continue;
            AdvanceRandomPair(&c->random);
            int32_t id=WalkerCreate(c->create,1,Seagulls,sx,c->spawnY[i],WalkerDirectionTop);
            c->walkers[id].animationFrame=(uint8_t)(CrtRandomNext(c->crtRandom)&31);
            uint32_t phase=CrtRandomNext(c->crtRandom);
            /* 0x004BBE5C: native sets up the current walker (0x00D056F8),
               not the new seagull; kept as written. */
            WalkerRecord *w=&c->walkers[*c->currentWalker];
            c->walkers[id].progressOnTile=(int8_t)(phase&7);
            WalkerCrossCountrySetup(w,w->crossCountryX,w->crossCountryY,w->destinationX*15,w->destinationY*15,0);
        }
    }
    if(generate && (*c->suppressed || *c->scenarioFlag)) {
        for(int32_t i=1;i<2000;i++) if(c->walkers[i].state && c->walkers[i].type==Flotsam) WalkerDelete(c->lifecycle,i);
        static const uint8_t variants[20]={3,1,3,2,1,3,2,3,2,1,3,3,2,3,3,3,1,2,0,1};
        static const int16_t ticks[20]={10,50,100,130,200,250,400,430,500,600,70,750,820,830,900,980,1010,1030,1200,1300};
        for(int i=0;i<20;i++) {
            int32_t id=WalkerCreate(c->create,1,Flotsam,x,y,WalkerDirectionTop);
            c->walkers[id].actionState=AnimalActionIdle;
            c->walkers[id].resourceId=variants[i];
            c->walkers[id].waitTicks=ticks[i];
        }
    }
}
static int32_t Add32(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
void LocustEventStartLive(const LocustEventContext *c) {
    if(*c->countdown!=-1) return;
    int32_t month=c->previousFloodMonth(c->userData);
    if(month!=Add32(*c->currentMonth,2)) {
        month=c->previousFloodMonth(c->userData);
        if(month!=Add32(*c->currentMonth,-10)) return;
    }
    *c->countdown=2632;
    for(int32_t i=1;i<=*c->highestBuilding;i++) {
        if(!(uint8_t)BuildingIsFarm(c->buildings,i)) continue;
        BuildingRecord *b=&c->buildings[i];
        for(int j=0;j<9;j++) {
            AdvanceRandomPair(&c->random);
            int32_t width=*c->mapWidth; /* native valid maps have width >= 4 */
            int32_t offset=(int32_t)c->random.values->random1_15Bit%(width/4);
            int32_t x=Add32((int32_t)((uint32_t)width*7u)/8,-offset);
            int32_t y=Add32((int32_t)((uint32_t)width*3u)/8,-offset);
            int32_t id=WalkerCreate(c->create,(uint8_t)*c->currentPlayer,Locust,x,y,WalkerDirectionTop);
            b->immigrantWalkerId=(int16_t)id;
            WalkerRecord *w=&c->walkers[id];
            w->actionState=LocustActionApproach;w->targetBuildingId=(int16_t)i;
            AdvanceRandomPair(&c->random);
            w->waitTicks=(int16_t)(c->random.values->random1_15Bit%300);
            w->displacedPeople=0;w->terrainUsage=TerrainUsageUnrestricted;
            w->destinationX=(int16_t)(b->x+j/3);w->destinationY=(int16_t)(b->y+j%3);
        }
        if(b->numWorkers>0) {
            b->farmLaborDays=0;b->numWorkers=0;
            int32_t id=b->farmLaborerId;
            if(id) {
                WalkerRecord *w=&c->walkers[id];
                if(w->state!=WalkerStateDead && w->type==Laborer) {w->state=WalkerStateDead;WalkerDetachFromTile(c->tileChain,id);}
                b->farmLaborerId=0;
            }
        }
    }
    /* A host without a sound device passes no sound state: the swarm still
       starts, as native does when the streams are not open. */
    if(c->sound!=NULL&&DigitalSoundStreamIsPlaying(c->sound,0,c->soundOps)) DigitalSoundStreamClose(c->sound,0,c->soundOps);
    *c->ambientFlag=1;
    if(c->sound==NULL) return;
    if(DigitalSoundStreamIsPlaying(c->sound,2,c->soundOps)) DigitalSoundStreamClose(c->sound,2,c->soundOps);
    (void)DigitalSoundStreamPlay(c->sound,"audio\\ambient\\locusts.mp3",2,1,c->soundOps);
}
