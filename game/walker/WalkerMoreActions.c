#include "map/TerrainFlags.h"
#include "walker/WalkerMoreActions.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include "map/TerrainQueries.h"
#define ADD(a,b) ((int32_t)((uint32_t)(a)+(uint32_t)(b)))
/* 0x004B21D0 */
void WalkerChooseRoadTurn(const WalkerRoadTurnContext *c,int32_t id)
{
    WalkerRecord *w=&c->walkers[id];
    int32_t cell=ADD(ADD(w->x,w->y*228),*c->gridBase);
    int32_t initial=MapGeneralDirection(w->x,w->y,w->destinationX,w->destinationY)&255;
    if(initial>=8) initial=0;
    int32_t forward=0,backward=4,stepsForward=0,stepsBackward=0;
    int32_t d=initial;
    for(;stepsForward<8;stepsForward++,d=(d+1)&7) {
        if(!(d&1)&&(c->terrain[ADD(cell,c->directions[d])]&TerrainFlagRoad)) { forward=d; break; }
    }
    d=initial;
    for(;stepsBackward<8;stepsBackward++,d=(d+7)&7) {
        if(!(d&1)&&(c->terrain[ADD(cell,c->directions[d])]&TerrainFlagRoad)) { backward=d; break; }
    }
    w->direction=(uint8_t)(stepsForward<=stepsBackward?forward:backward);
    w->roamTurnDirection=(uint8_t)(stepsForward<=stepsBackward?2:0xfe); /* 0x48 */
    w->roamTicksUntilTurn=5; /* 0x49 */
}
/* 0x0048E5E0 */
int32_t WalkerDispatchToFire(const WalkerFireDispatchContext *c,int32_t id)
{
    if(*c->burningCount<=0) return 0;
    WalkerRecord *w=&c->walkers[id];
    switch(w->actionState) { case WalkerActionDying:case WalkerActionFighting:case FiremanActionAtHome:case FiremanActionLeaving:case FiremanActionGoingToFire:case FiremanActionDousing:case 14:case 15: return 0; default:break; }
    w->attackTimer=(uint8_t)(w->attackTimer+1u);
    if(w->attackTimer<20) return 0;
    int32_t target=BuildingMaintenanceGetClosestBurningRuin(c->buildings,c->burningIds,*c->burningListCount,w->x,w->y,c->search);
    if(target<=0||*c->dispatchCount>25) return 0;
    BuildingRecord *b=&c->buildings[target];
    w->attackTimer=0;
    w->actionState=FiremanActionGoingToFire;
    w->destinationX=b->roadAccessX;
    w->destinationY=b->roadAccessY;
    w->entertainmentBuildingId=(int16_t)target;
    WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
    b->walkerId4=(int16_t)id;
    return 1;
}
/* 0x004BBC10 */
void FloodSpawnWalkers(const FloodWalkerSpawnContext *c)
{
    if(*c->suppressed) return;
    for(int32_t i=0;i<8;i++) {
        int32_t x=c->spawnX[i];
        if(x<=0) continue;
        int32_t index=*c->poolIndex;
        c->pool[index]=*c->random1_7;
        index=ADD(index,1);
        *c->poolIndex=index;
        if(index>=100) *c->poolIndex=0;
        uint32_t a=*c->iv1,b=*c->iv2;
        for(int32_t j=0;j<31;j++) {
            a=(a>>1)|(((a^(a>>4))&1u)<<30);
            b=(b>>1)|(((b^(b>>4))&1u)<<30);
        }
        *c->iv1=a; *c->iv2=b;
        *c->random1_15=a&0x7fff; *c->random1_7=a&0x7f; *c->random1_3=a&7;
        *c->random2_3=b&7; *c->random2_15=b&0x7fff; *c->random2_7=b&0x7f;
        int32_t id=WalkerCreate(c->create,1,FishWalker,x,c->spawnY[i],WalkerDirectionTop);
        uint32_t random=CrtRandomNext(c->crtRandom);
        c->walkers[id].animationFrame=(uint8_t)(random&31);
    }
}
