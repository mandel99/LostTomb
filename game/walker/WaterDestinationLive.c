#include "walker/WalkerMotionIds.h"
#include "walker/WalkerActionIds.h"
#include "map/TerrainFlags.h"
#include "walker/WaterDestinationLive.h"
_Static_assert(offsetof(WalkerRecord,paceBytes)==0x140,"walker field offsets");
_Static_assert(sizeof(DirectionPair32)==8,"coordinate table stride");
static void Store32(uint8_t *p,uint32_t value){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(value>>(8*i));}
static void Advance(const RandomGeneratorContext *c,int32_t action){
    RandomGeneratorValues *r=c->values;
    c->pool[*c->poolIndex]=r->random1_7Bit;
    int32_t next=(int32_t)((uint32_t)*c->poolIndex+1);*c->poolIndex=next;
    if(next>=100)*c->poolIndex=0;
    uint32_t a=r->seed1,b=r->seed2;
    for(int i=0;i<31;++i){a=(a>>1)|(((a^(a>>4))&1u)<<30);b=(b>>1)|(((b^(b>>4))&1u)<<30);}
    r->seed1=a;r->random1_3Bit=a&7;r->seed2=b;r->random2_15Bit=b&0x7fff;
    if(action==HerdAnimalActionGrazingAlt){r->random2_3Bit=b&7;r->random1_15Bit=a&0x7fff;r->random1_7Bit=a&127;r->random2_7Bit=b&127;}
    else{r->random1_15Bit=a&0x7fff;r->random2_7Bit=b&127;r->random2_3Bit=b&7;r->random1_7Bit=a&127;}
}
uint32_t WalkerWaterDestinationLive(const WaterDestinationLive *c,int32_t id,uint32_t action){
    WalkerRecord *w=&c->walkers[id];w->actionState=(uint8_t)action;uint32_t result;
    if(action==AnimalActionResting){Advance(&c->random,18);uint32_t v=c->random.values->random1_15Bit;result=v/100;
        w->waitTicks=(int16_t)(v%100+250);Store32(w->paceBytes+4,12);
    }else if(action==HerdAnimalActionGrazingAlt){
        Store32(w->paceBytes+4,12);Advance(&c->random,19);unsigned dir=c->random.values->random1_15Bit&7u,i;
        result=0;
        for(i=0;i<8;i++,dir=(dir+1)&7){int32_t off=(int32_t)((uint32_t)w->gridOffset+(uint32_t)c->directions[dir]);uint32_t flags=c->terrain[off];
            if((flags&TerrainFlagWater)&&!(flags&TerrainFlagOutsideMap)){
                w->destinationX=(int16_t)((uint16_t)w->x+(uint16_t)c->coordinates[dir].x);
                w->destinationY=(int16_t)((uint16_t)w->y+(uint16_t)c->coordinates[dir].y);result=(uint16_t)w->destinationY;break;
            }}
        if(i==8){int32_t x=id,y=(int32_t)action;int32_t found=MapRingActorSearch(c->search,w->x,w->y,0,0,TerrainFlagWater,&x,&y,5,id);
            if(!found){w->destinationX=w->x;w->destinationY=w->y;result=(uint16_t)w->x;}
            else{w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;result=((uint32_t)found&0xffff0000u)|(uint16_t)y;}}
    }else if(action==PredatorActionYawning){Store32(w->paceBytes+4,12);w->waitTicks=20;result=0;}
    else{result=c->otherDestination(c->user,id);Store32(w->paceBytes+4,7);w->waitTicks=200;}
    Store32(w->paceBytes+8,0);return result;
}
