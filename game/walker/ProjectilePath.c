#include "walker/ProjectilePath.h"
#include "walker/WalkerMotionIds.h"
#include "map/TerrainFlags.h"
#include "walker/CrossCountrySetup.h"
#include "walker/WalkerStateIds.h"

_Static_assert(offsetof(WalkerQueryRecord,targetWalkerId)==0x82,"linked target id");
_Static_assert(offsetof(WalkerQueryRecord,createdSequence)==0x86,"target sequence");
_Static_assert(offsetof(WalkerQueryRecord,targetWalkerCreatedSequence)==0x88,"expected sequence");

/* Whole mixed/artifacts/actor_civic_followup/ActorRouteLeaves.c algorithm. */
void WalkerCrossCountryUpdateError(volatile WalkerQueryRecord *r)
{
    const uint8_t axis=r->crossCountrySetup.axis;
    uint16_t error=(uint16_t)r->crossCountrySetup.error,component,other;
    if(axis==1){
        component=(uint16_t)r->crossCountrySetup.deltaY;
        if((int16_t)error<0)error=(uint16_t)((uint32_t)error+(uint32_t)component*2u);
        else{
            other=(uint16_t)r->crossCountrySetup.deltaX;
            component=(uint16_t)(component-other);
            error=(uint16_t)((uint32_t)error+(uint32_t)component*2u);
        }
        r->crossCountrySetup.error=(int16_t)error;
        r->crossCountrySetup.deltaX=(int16_t)((uint16_t)r->crossCountrySetup.deltaX-1u);
    }else{
        component=(uint16_t)r->crossCountrySetup.deltaX;
        if((int16_t)error<0)error=(uint16_t)((uint32_t)error+(uint32_t)component*2u);
        else{
            other=(uint16_t)r->crossCountrySetup.deltaY;
            component=(uint16_t)(component-other);
            error=(uint16_t)((uint32_t)error+(uint32_t)component*2u);
        }
        r->crossCountrySetup.error=(int16_t)error;
        r->crossCountrySetup.deltaY=(int16_t)((uint16_t)r->crossCountrySetup.deltaY-1u);
    }
}

/* Native captures each current/target WORD once, before the signed compare. */
static void StepPixel(volatile int16_t *current,const volatile int16_t *target)
{
    const int16_t from=*current,to=*target;
    if(from<to)*current=(int16_t)((uint16_t)from+1u);
    else if(from>to)*current=(int16_t)((uint16_t)from-1u);
}

void WalkerCrossCountryStepY(volatile WalkerQueryRecord *r)
{
    StepPixel(&r->crossCountryY,&r->crossCountrySetup.targetY);
}

void WalkerCrossCountryStepX(volatile WalkerQueryRecord *r)
{
    StepPixel(&r->crossCountryX,&r->crossCountrySetup.targetX);
}

/* Reuse whole old Targeting.c path algorithm. Native LEA multiplication and
 * map-address additions wrap32 before their WORD or pointer consumers. */
uint32_t WalkerProjectilePathClear(const ProjectilePathContext *c,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY)
{
    WalkerQueryRecord *scratch=&c->walkers[0];
    const int32_t base=*c->tileGridBaseOffset;
    const int32_t fromX=(int32_t)((uint32_t)x*15u);
    const int32_t fromY=(int32_t)((uint32_t)y*15u);
    int32_t grace=0;
    uint32_t grid=(uint32_t)base+(uint32_t)y*228u+(uint32_t)x;
    scratch->crossCountryX=(int16_t)fromX;
    scratch->crossCountryY=(int16_t)fromY;
    if((c->terrain[grid]&TerrainMaskWallGatehouse)!=0)grace=6;
    WalkerCrossCountrySetup(scratch,fromX,fromY,
        (int32_t)((uint32_t)targetX*15u),(int32_t)((uint32_t)targetY*15u),0);
    for(int32_t segment=0;segment<1000;++segment){
        for(int32_t step=0;step<8;++step){
            if((int32_t)scratch->crossCountrySetup.deltaX+
                (int32_t)scratch->crossCountrySetup.deltaY<=0)return 1;
            WalkerCrossCountryUpdateError(scratch);
            if(scratch->crossCountrySetup.axis==2){
                WalkerCrossCountryStepY(scratch);
                if(scratch->crossCountrySetup.error>=0){
                    scratch->crossCountrySetup.deltaX=(int16_t)(
                        (uint16_t)scratch->crossCountrySetup.deltaX-1u);
                    WalkerCrossCountryStepX(scratch);
                }
            }else{
                WalkerCrossCountryStepX(scratch);
                if(scratch->crossCountrySetup.error>=0){
                    scratch->crossCountrySetup.deltaY=(int16_t)(
                        (uint16_t)scratch->crossCountrySetup.deltaY-1u);
                    WalkerCrossCountryStepY(scratch);
                }
            }
        }
        scratch->x=(int16_t)(scratch->crossCountryX/15);
        scratch->y=(int16_t)(scratch->crossCountryY/15);
        if(grace>0){--grace;continue;}
        grid=(uint32_t)*c->tileGridBaseOffset+(uint32_t)(int32_t)scratch->y*228u+
            (uint32_t)(int32_t)scratch->x;
        const uint32_t terrain=c->terrain[grid];
        if((terrain&TerrainMaskTreeWallGatehouse)!=0)return 0;
        if((terrain&TerrainFlagBuilding)!=0&&(c->bitfields[grid]&0x0fu)!=0)return 0;
    }
    return 0;
}

uint32_t WalkerLinkedTargetValid(const WalkerQueryRecord *walkers,
    int32_t walkerId)
{
    const WalkerQueryRecord *walker=&walkers[walkerId];
    const int32_t targetId=walker->targetWalkerId;
    if(targetId<=0)return 0;
    const WalkerQueryRecord *target=&walkers[targetId];
    if(target->state!=WalkerStateAlive||target->actionState==WalkerActionDying)return 0;
    return target->createdSequence==walker->targetWalkerCreatedSequence;
}
