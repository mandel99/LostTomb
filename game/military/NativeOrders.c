#include "military/NativeOrders.h"
#include "walker/WalkerMotionIds.h"
#include "map/TerrainFlags.h"
#include "core/MemoryFill.h"
#include "core/StaticObjects.h"
#include "core/X87Numeric.h"
#include "ui/WarningIds.h"
#include "military/FormationIds.h"
#include "walker/WalkerTypeIds.h"

_Static_assert(sizeof(NativeLegionRecord)==144,"native formation stride");
_Static_assert(offsetof(NativeLegionRecord,standardWalkerId)==64 &&
    offsetof(NativeLegionRecord,cursedBySeth)==100 &&
    offsetof(NativeLegionRecord,monthsLowMorale)==102 &&
    offsetof(NativeLegionRecord,monthsVeryLowMorale)==115 &&
    offsetof(NativeLegionRecord,reserved10)==124 &&
    offsetof(NativeLegionRecord,reserved13)==132,
    "native order formation overlays");
_Static_assert(sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,alternativeLocationIndex)==0 &&
    offsetof(WalkerQueryRecord,targetWalkerId)==130 &&
    offsetof(WalkerQueryRecord,marchTilesMoved)==308 &&
    offsetof(WalkerQueryRecord,movementSpeed)==316 &&
    offsetof(WalkerQueryRecord,paceBytes)==320,
    "native order walker overlays");

static uint32_t RouteAdvance(int32_t *cursor)
{
    uint32_t next=(uint32_t)*cursor+1u;
    *cursor=(int32_t)next;
    if((int32_t)next>51983){*cursor=0;next=0;}
    return next;
}

static int RouteTileAllowed(const RoutingSearchState *s,uint32_t tile)
{
    const int8_t kind=s->landCitizen[tile];
    if(kind<0 && kind!=-3){
        if(kind!=-1 || (s->terrain[tile]&TerrainFlagRubble)==0)return 0;
    }
    if(kind==3 || kind==1)return 0;
    return kind<=4 || kind==6;
}

/* Whole current/old Unit02300 C. The four native neighbor blocks call the
 * actual friendly-combat query before reading the signed classification BYTE.
 * The route search's generic callback is deliberately not used here. */
uint32_t LegionCitizenRouteNoFerry(
    const NativeOrderRouteContext *c,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY)
{
    static const int32_t delta[4]={-228,1,228,-1};
    RoutingSearchState *const s=c->search;
    MemoryFillBytes((uint32_t *)(void *)s->distance,207936u,0);
    const uint32_t start=(uint32_t)s->gridStart+(uint32_t)y*228u+(uint32_t)x;
    s->sourceOffset=(int32_t)start;
    s->totalRoutesCalculated=(int32_t)((uint32_t)s->totalRoutesCalculated+1u);
    s->distance[start]=1;
    s->queueItems[0]=s->sourceOffset;
    s->queueHead=0;s->queueTail=1;
    uint32_t head=0,tail=1;
    const uint32_t target=(uint32_t)s->gridStart+
        (uint32_t)targetY*228u+(uint32_t)targetX;
    do{
        const uint32_t tile=(uint32_t)s->queueItems[head];
        if(tile==target)break;
        const uint32_t distance=(uint32_t)s->distance[tile]+1u;
        for(uint32_t i=0;i<4;++i){
            const uint32_t next=tile+(uint32_t)delta[i];
            if(s->distance[next]!=0)continue;
            if(MapNoFightingFriendly(c->friendly,(int32_t)next)!=0 &&
                RouteTileAllowed(s,next)){
                s->distance[next]=(int32_t)distance;
                s->queueItems[s->queueTail]=(int32_t)next;
                tail=RouteAdvance(&s->queueTail);
            }else tail=(uint32_t)s->queueTail;
        }
        head=RouteAdvance(&s->queueHead);
    }while(head!=tail);
    return s->distance[target]!=0;
}

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error The inherited-precision native order search requires MSVC Win32 x87.
#endif

/* Exact pinned DWORD constants56F480/484/488:0,1,FLT_MAX. These are binary32
 * operands; slope/intersection spills remain exact native TBYTE values. */
static const uint32_t losZeroBits=0,losOneBits=0x3f800000u;
static const uint32_t losMaxBits=0x7f7fffffu;

/* Reused complete ActorOrderLosNumeric C, retaining the native CW. */
void OrderLineSlopes80(int32_t deltaX,int32_t deltaY,
    Float80 *slope,Float80 *inverse)
{
    if(deltaX==0){
        __asm {
            fld dword ptr losMaxBits
            fld dword ptr losZeroBits
        }
    }else if(deltaY==0){
        __asm {
            fld dword ptr losZeroBits
            fld dword ptr losMaxBits
        }
    }else{
        __asm {
            fild deltaY
            fild deltaX
            fdivp st(1),st(0)
            fld dword ptr losOneBits
            fdiv st(0),st(1)
        }
    }
    __asm {
        mov eax,inverse
        fstp tbyte ptr[eax]
        mov eax,slope
        fstp tbyte ptr[eax]
    }
}

uint32_t OrderLineEqualMax80(const Float80 *value)
{
    uint16_t status;
    __asm {
        mov eax,value
        fld tbyte ptr[eax]
        fcom dword ptr losMaxBits
        fnstsw status
        fstp st(0)
    }
    return (status&0x4000u)!=0;
}

int32_t OrderLineIntersection80(int32_t origin,int32_t delta,
    const Float80 *ratio)
{
    Float80 result;
    __asm {
        mov eax,ratio
        fld tbyte ptr[eax]
        fild delta
        fmul st(0),st(1)
        fiadd origin
        fstp tbyte ptr result
        fstp st(0)
    }
    return (int32_t)(uint32_t)X87Truncate80(&result);
}

static int32_t WrapAdd(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t WrapSub(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t Sign(int32_t value)
{return value<0?-1:value>0?1:0;}
static uint32_t Magnitude(int32_t value)
{
    const uint32_t mask=value<0?UINT32_MAX:0;
    return ((uint32_t)value^mask)-mask;
}
static int32_t SquareSum(int32_t x,int32_t y)
{return (int32_t)((uint32_t)x*(uint32_t)x+(uint32_t)y*(uint32_t)y);}

static uint8_t TerrainLowByte(const NativeOrderLineContext *c,uint32_t tile)
{return *(const volatile uint8_t *)(const volatile void *)&c->terrain[tile];}

static int WaterReachable(const NativeOrderLineContext *c,uint32_t tile)
{
    if((TerrainLowByte(c,tile)&4u)==0)return 0;
    if((TerrainLowByte(c,tile-228u)&4u)==0)return 0;
    if((TerrainLowByte(c,tile+228u)&4u)==0)return 0;
    if((TerrainLowByte(c,tile+1u)&4u)==0)return 0;
    if((TerrainLowByte(c,tile-1u)&4u)==0)return 0;
    if(c->water->routingTiles[tile]==0xff)return 0;
    return (int32_t)c->water->distance[tile]>0;
}

/* Whole Unit00087 C, with the genuine0051CE90 water-distance algorithm and
 * shared0056133C truncate body. No endpoint callback or host double arithmetic. */
int32_t LegionWaterFarthestOnLine(
    const NativeOrderLineContext *c,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY,
    int32_t *resultX,int32_t *resultY)
{
    int32_t best=0,bestX=x,bestY=y,working;
    Float80 slope,inverse;
    if(x==targetX && y==targetY){*resultX=x;*resultY=y;return 0;}
    (void)WaterRoutingBuildDistance(c->water,x,y);
    const int32_t dx=WrapSub(targetX,x),dy=WrapSub(targetY,y);
    const int32_t stepX=Sign(dx),stepY=Sign(dy);
    const uint32_t nx=Magnitude(dx),ny=Magnitude(dy);
    OrderLineSlopes80(dx,dy,&slope,&inverse);
    uint32_t row=(uint32_t)*c->water->origin+(uint32_t)y*228u;
    working=y;
    for(int32_t remaining=(int32_t)ny;remaining>0;--remaining){
        if(!OrderLineEqualMax80(&inverse)){
            row+=(uint32_t)stepY*228u;working=WrapAdd(working,stepY);
            const int32_t candidate=OrderLineIntersection80(x,WrapSub(working,y),&inverse);
            if(WaterReachable(c,row+(uint32_t)candidate)){
                const int32_t metric=SquareSum(WrapSub(working,y),WrapSub(candidate,x));
                if(metric>=best){best=metric;bestX=candidate;bestY=working;}
            }
        }
    }
    working=x;
    for(int32_t remaining=(int32_t)nx;remaining>0;--remaining){
        if(!OrderLineEqualMax80(&slope)){
            working=WrapAdd(working,stepX);
            const int32_t candidate=OrderLineIntersection80(y,WrapSub(working,x),&slope);
            const uint32_t tile=(uint32_t)*c->water->origin+
                (uint32_t)candidate*228u+(uint32_t)working;
            if(WaterReachable(c,tile)){
                const int32_t metric=SquareSum(WrapSub(working,x),WrapSub(candidate,y));
                if(metric>=best){best=metric;bestX=working;bestY=candidate;}
            }
        }
    }
    *resultX=bestX;*resultY=bestY;return best;
}

static volatile uint32_t *FormationDword(volatile NativeLegionRecord *f,uint32_t offset)
{return (volatile uint32_t *)((volatile uint8_t *)f+offset);}
static volatile int16_t *FormationWord(volatile NativeLegionRecord *f,uint32_t offset)
{return (volatile int16_t *)((volatile uint8_t *)f+offset);}
static volatile int32_t *WalkerTargetY(volatile WalkerQueryRecord *w)
{return (volatile int32_t *)((volatile uint8_t *)w+320u);}

static int OrderEligible(const NativeLegionOrderContext *c,
    volatile NativeLegionRecord *f,int32_t id,int skipFighting)
{
    const uint8_t action=c->walkers[id].actionState;
    if(action==WalkerActionDying || (skipFighting && action==WalkerActionFighting) ||
        f->monthsVeryLowMorale!=0 || f->monthsLowMorale>1)return 0;
    return (uint8_t)WalkerActionIs6_7_22Or23(c->walkers,id)==0;
}

static void OrderRouteFromFormation(const NativeLegionOrderContext *c,
    volatile NativeLegionRecord *f)
{
    const int32_t y=f->y,x=f->x;
    (void)MapRoutingCitizenAccess(c->route.search,x,y,-2,-2);
}

/* Whole current/old Unit01467 C, preserving the native two member phases. */
uint32_t FormationLegionMoveToNative(
    const NativeLegionOrderContext *c,
    int32_t x,int32_t y,int32_t formationId,uint8_t quiet)
{
    volatile NativeLegionRecord *const f=&c->formations[formationId];
    if(*c->commandLocked)return 0;
    const int32_t leader=f->standardWalkerId;
    OrderRouteFromFormation(c,f);
    int32_t fromX,fromY;
    if(*FormationDword(f,132u)!=0){fromY=f->y;fromX=f->x;}
    else{fromY=c->walkers[leader].y;fromX=c->walkers[leader].x;}
    if(!LegionCitizenRouteNoFerry(&c->route,fromX,fromY,x,y)){
        CityWarningPost(c->warnings,WarningCompanyCannotReachIntendedDestination);return 0;
    }
    const uint32_t tile=(uint32_t)c->route.search->gridStart+(uint32_t)y*228u+(uint32_t)x;
    if(c->route.search->distance[tile]<=0)return 0;
    if(x==f->x && y==f->y)return 0;
    if(f->cursedBySeth!=0)return 0;
    f->orderX=(int16_t)x;f->orderY=(int16_t)y;f->deploymentBlocked=0;
    if(quiet)return 1;
    if(f->morale<=20)CityWarningPost(c->warnings,WarningCompanyMoraleTooLowRespond);
    if(f->strengthClass==Charioteer && c->walkers[f->memberIds[0]].actionState==SoldierActionCharging &&
        *c->buttonParameter!=1){
        for(uint32_t i=0;i<16;++i){
            const int32_t id=f->memberIds[i];if(id==0)break;
            volatile WalkerQueryRecord *const w=&c->walkers[id];
            if(!OrderEligible(c,f,id,0))continue;
            if(f->monthsLowMorale==1)FormationChangeMoraleNative(c->formations,formationId,10);
            const uint32_t selected=*c->currentWalkerId;
            w->alternativeLocationIndex=0;w->marchTilesMoved=0;f->movementMode=FormationLayoutCharge;
            w->movementSpeed=w->x;*WalkerTargetY(w)=w->y;w->actionState=SoldierActionChargeEngaging;
            c->walkers[selected].animationFrame=0;
        }
    }
    for(uint32_t i=0;i<16;++i){
        const int32_t id=f->memberIds[i];if(id==0)break;
        volatile WalkerQueryRecord *const w=&c->walkers[id];
        if(!OrderEligible(c,f,id,1))continue;
        if(f->monthsLowMorale==1)FormationChangeMoraleNative(c->formations,formationId,10);
        w->alternativeLocationIndex=0;w->actionState=SoldierActionMarching;
        WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
    }
    return 1;
}

/* Whole Unit01468 C. The attack target is searched in native nine-tile order;
 * accepted orders retain the old formation coordinates, rather than cx/cy. */
uint32_t FormationLegionAttackNearNative(
    const NativeLegionOrderContext *c,
    int32_t x,int32_t y,int32_t formationId,uint32_t task)
{
    static const int32_t delta[9][2]={{-1,-1},{-1,0},{-1,1},{0,-1},{0,0},{0,1},{1,-1},{1,0},{1,1}};
    volatile NativeLegionRecord *const f=&c->formations[formationId];
    const uint8_t blocked=*c->commandLocked;
    const int32_t leader=f->standardWalkerId;
    if(blocked)return 0;
    OrderRouteFromFormation(c,f);
    uint32_t index;int32_t cx=0,cy=0;
    for(index=0;index<9;++index){
        cy=WrapAdd(y,delta[index][1]);cx=WrapAdd(x,delta[index][0]);
        const int32_t ay=c->walkers[leader].y,ax=c->walkers[leader].x;
        if(LegionCitizenRouteNoFerry(&c->route,ax,ay,cx,cy))break;
    }
    if(index==9){CityWarningPost(c->warnings,WarningCompanyCannotReachIntendedDestination);return 0;}
    const uint32_t tile=(uint32_t)c->route.search->gridStart+(uint32_t)cy*228u+(uint32_t)cx;
    if(c->route.search->distance[tile]<=0)return 0;
    const int16_t oldX=f->x;
    if(cx==oldX && cy==f->y)return 0;
    if(f->cursedBySeth!=0)return 0;
    f->orderX=oldX;f->orderY=f->y;f->deploymentBlocked=0;*FormationDword(f,140u)=task;
    if(f->morale<=20)CityWarningPost(c->warnings,WarningCompanyMoraleTooLowRespond);
    if(f->strengthClass==Charioteer && c->walkers[f->memberIds[0]].actionState==SoldierActionCharging &&
        *c->buttonParameter!=1){
        for(uint32_t i=0;i<16;++i){
            const int32_t id=f->memberIds[i];if(id==0)break;
            volatile WalkerQueryRecord *const w=&c->walkers[id];
            if(!OrderEligible(c,f,id,0))continue;
            if(f->monthsLowMorale==1)FormationChangeMoraleNative(c->formations,formationId,10);
            w->alternativeLocationIndex=0;w->marchTilesMoved=0;
            w->movementSpeed=w->x;*WalkerTargetY(w)=w->y;
            w->actionState=SoldierActionAttacking;w->targetWalkerId=0;
            c->walkers[*c->currentWalkerId].animationFrame=0;
        }
    }
    for(uint32_t i=0;i<16;++i){
        const int32_t id=f->memberIds[i];if(id==0)break;
        volatile WalkerQueryRecord *const w=&c->walkers[id];
        if(!OrderEligible(c,f,id,1))continue;
        if(f->monthsLowMorale==1)FormationChangeMoraleNative(c->formations,formationId,10);
        w->alternativeLocationIndex=0;w->actionState=SoldierActionAttacking;w->targetWalkerId=0;
        WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
    }
    return 1;
}

/* Whole Unit01469 C. Native WORD7E=1, WORD80=0 precede the warning. */
uint32_t FormationLegionReturnToFortNative(
    const NativeLegionOrderContext *c,int32_t x,int32_t y,int32_t formationId)
{
    volatile NativeLegionRecord *const f=&c->formations[formationId];
    const uint8_t blocked=*c->commandLocked;
    const int32_t leader=f->standardWalkerId;
    if(blocked)return 0;
    OrderRouteFromFormation(c,f);
    const int32_t ay=c->walkers[leader].y,ax=c->walkers[leader].x;
    if(!LegionCitizenRouteNoFerry(&c->route,ax,ay,x,y)){
        CityWarningPost(c->warnings,WarningCompanyCannotReachIntendedDestination);return 0;
    }
    const uint32_t tile=(uint32_t)c->route.search->gridStart+(uint32_t)y*228u+(uint32_t)x;
    if(c->route.search->distance[tile]<=0)return 0;
    if(x==f->x && y==f->y)return 0;
    if(f->cursedBySeth!=0)return 0;
    f->orderX=(int16_t)x;f->orderY=(int16_t)y;
    *FormationWord(f,126u)=1;*FormationWord(f,128u)=0;f->deploymentBlocked=0;
    if(f->morale<=20)CityWarningPost(c->warnings,WarningCompanyMoraleTooLowRespond);
    f->movementMode=FormationLayoutColumn;
    for(uint32_t i=0;i<16;++i){
        const int32_t id=f->memberIds[i];if(id==0)break;
        volatile WalkerQueryRecord *const w=&c->walkers[id];
        if(!OrderEligible(c,f,id,1))continue;
        if(f->monthsLowMorale==1)FormationChangeMoraleNative(c->formations,formationId,10);
        w->alternativeLocationIndex=0;w->marchTilesMoved=0;
        w->movementSpeed=w->x;*WalkerTargetY(w)=w->y;w->actionState=SoldierActionCharging;
        WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
    }
    return 1;
}

/* Whole Unit01470 C. The cached home tile survives the real route query. */
void FormationLegionToStandardNative(
    const NativeLegionOrderContext *c,int32_t formationId,int32_t command)
{
    volatile NativeLegionRecord *const f=&c->formations[formationId];
    const int32_t leader=f->standardWalkerId;
    int32_t id;
    if(command!=0 && (id=(int32_t)*FormationDword(f,132u))!=0){
        volatile WalkerQueryRecord *const w=&c->walkers[id];
        w->actionState=(uint8_t)command;
        int32_t x,y,outX,outY;
        if(command==-1){x=f->x;y=f->y;}else{x=f->homeX;y=f->homeY;}
        const int32_t ay=w->y,ax=w->x;
        (void)LegionWaterFarthestOnLine(&c->line,ax,ay,x,y,&outX,&outY);
        w->destinationX=(int16_t)outX;w->destinationY=(int16_t)outY;
        w->shipLandingX=(int16_t)x;w->shipLandingY=(int16_t)y;
        WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);return;
    }
    OrderRouteFromFormation(c,f);
    const int32_t y=f->homeY,x=f->homeX;
    const uint32_t tile=(uint32_t)c->route.search->gridStart+(uint32_t)y*228u+(uint32_t)x;
    const int32_t ay=c->walkers[leader].y,ax=c->walkers[leader].x;
    if(!LegionCitizenRouteNoFerry(&c->route,ax,ay,x,y)){
        CityWarningPost(c->warnings,WarningCompanyCannotReachIntendedDestination);return;
    }
    if(c->route.search->distance[tile]<=0 || f->cursedBySeth!=0)return;
    f->deploymentBlocked=1;
    for(uint32_t i=0;i<16;++i){
        id=f->memberIds[i];if(id==0)break;
        if(!OrderEligible(c,f,id,1))continue;
        if(f->monthsLowMorale==1)FormationChangeMoraleNative(c->formations,formationId,10);
        c->walkers[id].actionState=SoldierActionReturningToRest;
        WalkerDetachSlotLink(c->walkers,c->slotWalkers,id);
    }
}

/* Whole85-instruction406FB0 C. This parent has no refuses-orders query.
 * ECX's selected walker is cached across members and reloaded after morale. */
void LegionReturnButtonNative(const NativeLegionOrderContext *c)
{
    const uint32_t formationId=*c->selectedFormationId;
    volatile NativeLegionRecord *const f=&c->formations[formationId];
    if(f->deploymentStatus>=0 || f->deploymentBlocked==1 || *c->commandLocked!=0)return;
    if(f->strengthClass==Charioteer && c->walkers[f->memberIds[0]].actionState==SoldierActionCharging &&
        *c->buttonParameter!=1){
        uint32_t selected=*c->currentWalkerId;
        for(uint32_t i=0;i<16;++i){
            const int32_t id=f->memberIds[i];if(id==0)break;
            volatile WalkerQueryRecord *const w=&c->walkers[id];
            if(w->actionState==WalkerActionDying || f->monthsVeryLowMorale!=0)continue;
            const uint8_t mode=f->monthsLowMorale;if(mode>1)continue;
            if(mode==1){
                FormationChangeMoraleNative(c->formations,(int32_t)formationId,10);
                selected=*c->currentWalkerId;
            }
            w->alternativeLocationIndex=0;w->marchTilesMoved=0;
            w->movementSpeed=w->x;*WalkerTargetY(w)=w->y;w->actionState=SoldierActionDeployed;
            c->walkers[selected].animationFrame=0;
        }
    }
    FormationLegionToStandardNative(c,(int32_t)formationId,14);
    (void)NativeReturnZero();
    *c->redrawUnits=1;*c->redrawCity=1;
}
