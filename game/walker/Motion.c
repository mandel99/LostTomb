#include "walker/Contact.h"
#include "map/TerrainFlags.h"
#include "walker/ProjectilePath.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(offsetof(WalkerQueryRecord,previousX)==0x18,"old coordinate X");
_Static_assert(offsetof(WalkerQueryRecord,previousY)==0x1a,"old coordinate Y");
_Static_assert(offsetof(WalkerQueryRecord,crossCountryTerrainTimer)==0x40,"terrain timer");
_Static_assert(offsetof(WalkerQueryRecord,combatDelay)==0x6a,"contact BYTE");
_Static_assert(offsetof(WalkerQueryRecord,heightAdjustedTicks)==0x77,"height timer");
_Static_assert(offsetof(WalkerQueryRecord,targetHeight)==0x79,"target height");

/* Whole3FF0 from old mixed ActorRoutePixels C; all movement children real C. */
int32_t WalkerCrossCountryAdvance(const WalkerMotionContext *c,
    int32_t id,int32_t steps)
{
    WalkerQueryRecord *a=&c->tileChain->walkers[id];
    int32_t arrived=0;
    WalkerDetachFromTile(c->tileChain,id);
    for(int32_t step=0;step<steps;++step){
        const uint8_t phase=a->missileDamage;
        a->missileDamage=phase?(uint8_t)(phase-1u):0;
        if((int32_t)a->crossCountrySetup.deltaY+(int32_t)a->crossCountrySetup.deltaX<=0){arrived=1;break;}
        WalkerCrossCountryUpdateError(a);
        if(a->crossCountrySetup.axis==2){
            WalkerCrossCountryStepY(a);
            if(a->crossCountrySetup.error>=0){
                a->crossCountrySetup.deltaX=(int16_t)((uint16_t)a->crossCountrySetup.deltaX-1u);
                WalkerCrossCountryStepX(a);
            }
        }else{
            WalkerCrossCountryStepX(a);
            if(a->crossCountrySetup.error>=0){
                a->crossCountrySetup.deltaY=(int16_t)((uint16_t)a->crossCountrySetup.deltaY-1u);
                WalkerCrossCountryStepY(a);
            }
        }
    }
    a->x=(int16_t)(a->crossCountryX/15);
    const int32_t y=a->crossCountryY/15;
    const uint32_t base=(uint32_t)*c->tileGridBaseOffset;
    a->y=(int16_t)y;
    const uint32_t tile=base+(uint32_t)(int32_t)a->x+(uint32_t)y*228u;
    a->gridOffset=(int32_t)tile;
    /* Native is BYTE at terrain+tile*4; the pool's pointer unit stays DWORD. */
    if((*(const uint8_t *)&c->terrain[tile]&TerrainFlagBuilding)!=0)a->crossCountryTerrainTimer=8;
    else{
        const uint8_t timer=a->crossCountryTerrainTimer;
        if(timer!=0)a->crossCountryTerrainTimer=(uint8_t)(timer-1u);
    }
    WalkerAttachToTile(c->tileChain,id);
    return arrived;
}

/* Whole old bridge-height C algorithm, inlined by Native3C60. No second owner. */
static uint8_t BridgeHeight(uint8_t sprite)
{
    switch(sprite){
    case 0:return 0;
    case 1:case 4:return 15;
    case 2:return 27;
    case 3:case 6:case 7:case 8:case 9:case 10:return 14;
    case 5:case 13:return 30;
    default:return 36;
    }
}

void WalkerMoveToNextTile(const WalkerMotionContext *c,int32_t id)
{
    static const int8_t dx[8]={0,1,1,1,0,-1,-1,-1};
    static const int8_t dy[8]={-1,-1,0,1,1,1,0,-1};
    static const int32_t delta[8]={-228,-227,1,229,228,227,-1,-229};
    WalkerQueryRecord *a=&c->tileChain->walkers[id];
    const int16_t oldX=a->x,oldY=a->y;
    uint32_t direction,tile,terrain;
    uint8_t kind,sprite;
    if((int8_t)a->direction>=8)return;
    WalkerDetachFromTile(c->tileChain,id);
    direction=(uint32_t)(int32_t)(int8_t)a->direction;
    if(direction>7u)return;
    if(dy[direction])a->y=(int16_t)((uint16_t)a->y+dy[direction]);
    if(dx[direction])a->x=(int16_t)((uint16_t)a->x+dx[direction]);
    a->gridOffset=(int32_t)((uint32_t)a->gridOffset+(uint32_t)delta[direction]);
    WalkerAttachToTile(c->tileChain,id);
    tile=(uint32_t)a->gridOffset;terrain=c->terrain[tile];
    if((terrain&0x40000040u)==0)a->isOnRoad=0;
    else{
        a->isOnRoad=1;
        if((terrain&TerrainFlagWater)!=0&&(sprite=c->bridgeSprites[tile])!=0){
            /* Query records start atBCD5F8; movement views start eight bytes later. */
            a->heightAdjustedTicks=18;a->targetHeight=BridgeHeight(sprite);
        }
    }
    kind=a->type;
    if(kind!=Transport&&kind!=Warship&&kind!=EnemyTransport&&kind!=EnemyWarship&&kind!=EgyptianWarship&&kind!=EgyptianTransport){
        tile=(uint32_t)a->gridOffset;
        WalkerContactChain(c->contact,id,c->contact->gridHeads[tile]);
    }
    a->previousX=oldX;a->previousY=oldY;
}
