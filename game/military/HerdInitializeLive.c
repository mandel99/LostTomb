#include "military/HerdInitializeLive.h"
#include "walker/WalkerActionIds.h"
#include "map/OrientationIds.h"
#include "military/FormationRecord.h"

static void PushRandom(const RandomGeneratorContext *r)
{
    const int32_t i=*r->poolIndex;
    r->pool[i]=r->values->random1_7Bit;
    *r->poolIndex=i+1;
}
static void AdvanceSeeds(const RandomGeneratorContext *r)
{
    if (*r->poolIndex>=100) *r->poolIndex=0;
    RandomGeneratorValues *v=r->values;
    uint32_t a=v->seed1,b=v->seed2;
    for (int i=0;i<31;++i) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    v->random1_15Bit=a&0x7fff; v->random1_7Bit=a&0x7f;
    v->random1_3Bit=a&7; v->random2_15Bit=b&0x7fff;
    v->random2_7Bit=b&0x7f; v->random2_3Bit=b&7;
    v->seed1=a; v->seed2=b;
}
static void AdvanceRandom(const RandomGeneratorContext *r)
{
    PushRandom(r); AdvanceSeeds(r);
}
static int32_t PointX(const HerdInitializeLive *c,int mode,int i)
{ return mode ? c->wideX[i] : c->shortX[i]; }
static int32_t PointY(const HerdInitializeLive *c,int mode,int i)
{ return mode ? c->wideY[i] : c->shortY[i]; }
static void InitializeGroup(const HerdInitializeLive *c,int mode,int point,
    int32_t type,int32_t count,int32_t id)
{
    FormationRecord *f=&c->formations[id];
    f->destinationX=(int16_t)PointX(c,mode,point);
    f->destinationY=(int16_t)PointY(c,mode,point);
    f->herdAction=0;
    f->herdKind=(uint8_t)(mode+1);
    f->waitTicks=24;
    f->maximumWalkers=(uint8_t)count;
    const HerdSpawnOffset *offsets=mode?c->wideOffsets:c->shortOffsets;
    for (int32_t ordinal=0;ordinal<count;++ordinal) {
        AdvanceRandom(c->random);
        int32_t n=ordinal;
        for (int attempt=0;attempt<16;++attempt) {
            int32_t x=PointX(c,mode,point)+offsets[n].x;
            int32_t y=PointY(c,mode,point)+offsets[n].y;
            int32_t tile=*c->gridOrigin+x+228*y;
            if ((uint8_t)c->terrainAllowed(c->userData,c->terrain[tile],(int8_t)mode)!=0) break;
            if (++n>=16) n=0;
        }
        /* Native creates a member even after all sixteen terrain tests fail. */
        AdvanceRandom(c->random);
        int32_t x=PointX(c,mode,point)+offsets[n].x;
        int32_t y=PointY(c,mode,point)+offsets[n].y;
        int32_t walkerId=c->create(c->userData,1,type,x,y,
            (int8_t)(c->random->values->seed1&7));
        WalkerRecord *w=&c->walkers[walkerId];
        const int32_t poolIndex=*c->random->poolIndex;
        c->random->pool[poolIndex]=c->random->values->random1_7Bit;
        w->actionState=AnimalActionHidden;
        w->formationIndex=(int16_t)id;
        if (!mode) w->waitTicks=0;
        *c->random->poolIndex=poolIndex+1;
        AdvanceSeeds(c->random);
        w->waitTicks=(int16_t)((c->random->values->random1_15Bit%25)*(mode?1u:4u));
        w->indexInFormation=(uint8_t)ordinal;
    }
}
/* 0x004BB3F0 */
void HerdsInitializeLive(const HerdInitializeLive *c)
{
    const int32_t difficulty=(uint8_t)*c->difficulty;
    const int32_t wideType=c->wideRules[difficulty].walkerType;
    const int32_t wideCount=c->wideRules[difficulty].memberCount;
    const int32_t idx=(int32_t)*c->variant+difficulty*2;
    const int32_t shortType=c->shortRules[idx].walkerType;
    const int32_t shortCount=c->shortRules[idx].memberCount;
    if (*c->suppress) return;
    for (int mode=0;mode<2;++mode) {
        int32_t type=mode?wideType:shortType;
        int32_t count=mode?wideCount:shortCount;
        for (int i=0;i<4;++i) {
            int32_t x=PointX(c,mode,i);
            if (x<=0) continue;
            int32_t y=PointY(c,mode,i);
            int32_t d=(uint8_t)*c->difficulty;
            int32_t allocationMode=mode?c->wideRules[d].allocationMode:
                c->shortRules[(int32_t)*c->variant+d*2].allocationMode;
            int32_t id=c->allocate(c->userData,type,allocationMode,OrientationTop,x,y);
            if (id>0) InitializeGroup(c,mode,i,type,count,id);
        }
    }
}
