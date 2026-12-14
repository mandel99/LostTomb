#include "ui/UnitCommandUi.h"
#include "walker/WalkerMotionIds.h"
#include "map/TerrainFlags.h"
#include "core/StaticObjects.h"
#include "walker/WalkerTypeIds.h"
#include "military/FormationIds.h"

_Static_assert(sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,requestEventId)==306 &&
    offsetof(WalkerQueryRecord,savedSourceX)==332 &&
    offsetof(WalkerQueryRecord,transportOrder15c)==348,
    "native command walker fields");
_Static_assert(sizeof(NativeLegionRecord)==144 &&
    offsetof(NativeLegionRecord,previousMovementMode)==98 &&
    offsetof(NativeLegionRecord,enemyType)==106 &&
    offsetof(NativeLegionRecord,reserved074)==116,
    "native borrowed legion order fields");

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b)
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

static uint8_t TerrainByte(const NativeOrderLineContext *c,uint32_t tile)
{return *(const volatile uint8_t *)(const volatile void *)&c->terrain[tile];}

static int LandClear(const NativeOrderLineContext *c,uint32_t tile)
{
    const uint32_t flags=c->terrain[tile];
    if((flags&0x40u)!=0)return 1;
    if((flags&4u)!=0)return 0;
    static const int32_t delta[8]={-228,228,1,-1,-227,-229,229,227};
    for(uint32_t i=0;i<8;++i)
        if((TerrainByte(c,tile+(uint32_t)delta[i])&4u)!=0)return 0;
    return 1;
}

/* Complete existing Unit00086 C; the real shared native-order x87 helpers
 * retain extended intermediates and inherited control-word precision. */
int32_t UnitLandFarthestOnLine(const NativeOrderLineContext *c,
    int32_t x,int32_t y,int32_t targetX,int32_t targetY,
    int32_t *resultX,int32_t *resultY)
{
    const int32_t deltaX=Sub(targetX,x),deltaY=Sub(targetY,y);
    const int32_t stepX=Sign(deltaX),stepY=Sign(deltaY);
    const uint32_t nx=Magnitude(deltaX),ny=Magnitude(deltaY);
    int32_t best=0,bestX=x,bestY=y,working;
    Float80 slope,inverse;
    if(x==targetX && y==targetY){*resultX=x;*resultY=y;return 0;}
    OrderLineSlopes80(deltaX,deltaY,&slope,&inverse);
    uint32_t row=(uint32_t)*c->water->origin+(uint32_t)y*228u;
    working=y;
    for(int32_t remaining=(int32_t)ny;remaining>0;--remaining){
        if(!OrderLineEqualMax80(&inverse)){
            working=Add(working,stepY);row+=(uint32_t)stepY*228u;
            const int32_t candidate=OrderLineIntersection80(x,Sub(working,y),&inverse);
            if(LandClear(c,row+(uint32_t)candidate)){
                const int32_t metric=SquareSum(Sub(candidate,x),Sub(working,y));
                if(metric>=best){best=metric;bestX=candidate;bestY=working;}
            }
        }
    }
    working=x;
    for(int32_t remaining=(int32_t)nx;remaining>0;--remaining){
        if(!OrderLineEqualMax80(&slope)){
            working=Add(working,stepX);
            const int32_t candidate=OrderLineIntersection80(y,Sub(working,x),&slope);
            const uint32_t tile=(uint32_t)*c->water->origin+(uint32_t)candidate*228u+(uint32_t)working;
            if(LandClear(c,tile)){
                const int32_t metric=SquareSum(Sub(working,x),Sub(candidate,y));
                if(metric>=best){best=metric;bestX=working;bestY=candidate;}
            }
        }
    }
    *resultX=bestX;*resultY=bestY;
    const int32_t actualX=*resultX;
    row=(uint32_t)*c->water->origin+(uint32_t)bestY*228u+(uint32_t)actualX;
    if(actualX!=x || bestY!=y)return best;
    if((TerrainByte(c,row-228u)&4u)==0){*resultY=Add(bestY,-1);return best;}
    if((TerrainByte(c,row-227u)&4u)==0){*resultY=Add(bestY,-1);*resultX=Add(*resultX,1);return best;}
    if((TerrainByte(c,row+228u)&4u)==0){*resultY=Add(bestY,1);return best;}
    if((TerrainByte(c,row-229u)&4u)==0){*resultY=Add(bestY,-1);*resultX=Add(*resultX,-1);return best;}
    if((TerrainByte(c,row+1u)&4u)==0){*resultX=Add(actualX,1);return best;}
    if((TerrainByte(c,row+229u)&4u)==0){*resultY=Add(bestY,1);*resultX=Add(*resultX,1);return best;}
    if((TerrainByte(c,row-1u)&4u)==0){*resultX=Add(actualX,-1);return best;}
    if((TerrainByte(c,row+227u)&4u)==0){*resultY=Add(bestY,1);*resultX=Add(*resultX,-1);}
    return best;
}

/* Existing Unit02334 C, with wrapping signed differences and the real
 * percentage algorithm's exceptional result propagated instead of hidden. */
UnitDirectionResult UnitTargetDirection(
    int32_t x,int32_t y,int32_t targetX,int32_t targetY)
{
    UnitDirectionResult result={PercentageScaleValue,0};
    const int32_t dx=targetX<x?Sub(x,targetX):Sub(targetX,x);
    const int32_t dy=targetY<y?Sub(y,targetY):Sub(targetY,y);
    int32_t ratio=100;
    if(dy<dx || dx<dy){
        const PercentageScaleResult p=dy<dx?
            ScaleValueToPercent(dx,dy):ScaleValueToPercent(dy,dx);
        result.status=p.status;
        if(p.status!=PercentageScaleValue)return result;
        ratio=dy<dx?p.value:(int32_t)(0u-(uint32_t)p.value);
    }
    if(x==targetX){
        if(targetY<y)return result;
        if(y<targetY){result.direction=WalkerDirectionBottom;return result;}
    }
    if(targetX<x){
        if(y==targetY)result.direction=WalkerDirectionLeft;
        else if(targetY<y)result.direction=ratio>399?WalkerDirectionLeft:(uint8_t)(((uint32_t)(ratio<-399)-1u)&7u);
        else result.direction=ratio>399?WalkerDirectionLeft:(uint8_t)((ratio>-400)+4);
    }else if(targetX>x){
        if(y==targetY)result.direction=WalkerDirectionRight;
        else if(y<=targetY)result.direction=ratio>399?WalkerDirectionRight:(uint8_t)((ratio<-399)+3);
        else result.direction=ratio>399?WalkerDirectionRight:(uint8_t)(ratio>-400);
    }
    return result;
}

static uint32_t CursorTile(const UnitCommandUiContext *c)
{return (uint32_t)*c->gridStart+(uint32_t)*c->cursorY*228u+(uint32_t)*c->cursorX;}
static void Redraw(const UnitCommandUiContext *c)
{*c->orders->redrawUnits=1;*c->orders->redrawCity=1;}

/* Both existing data models bind one shared algorithm, with no pool copies. */
void UnitLegionOrderButton(const UnitCommandUiContext *c)
{
    const uint32_t id=*c->orders->selectedFormationId;
    NativeLegionRecord *const f=&c->orders->formations[id];
    uint8_t *const bytes=(uint8_t *)(void *)f;
    const LegionOrderBorrowedState borrowed={id,
        {&f->strengthClass,f->memberIds,&f->hasMilitaryTraining,&f->movementMode,&f->morale,
            &f->previousMovementMode,(int16_t *)(void *)(bytes+124),
            (const int16_t *)(const void *)(bytes+126),&f->deploymentStatus,
            &f->monthsLowMorale,&f->enemyType,&f->monthsVeryLowMorale,
            bytes+119,(uint32_t *)(void *)(bytes+140)},
        {(uint8_t *)(void *)c->orders->walkers,sizeof(*c->orders->walkers),
            0,1,20,22,56,308,316,320},
        c->buttonParameter,c->orders->currentWalkerId,c->activeFormationId,
        c->orders->commandLocked,c->orders->redrawUnits,c->orders->redrawCity};
    LegionOrderButtonBorrowed(&borrowed);
}

typedef struct DockResolution {
    FerryMapContext *shore;
    int32_t oldX,oldY;
    uint8_t used;
} DockResolution;

static void ResolveDock(void *user,int32_t x,int32_t y,uint8_t size,
    int16_t *resultX,int16_t *resultY)
{
    DockResolution *const r=user;
    r->oldY=*r->shore->resultY;r->oldX=*r->shore->resultX;r->used=1;
    (void)MapWaterTileNextTo(r->shore,x,y,size);
    *resultX=(int16_t)*r->shore->resultX;*resultY=(int16_t)*r->shore->resultY;
}

/* Reuse the canonical complete dock selection/assignment C. This callback
 * reaches the real shore query, not a replacement result or game model. */
void UnitAssignDock(void *context,int32_t walkerId)
{
    const UnitCommandUiContext *const c=context;
    DockResolution resolution={c->shore,0,0,0};
    TransportAssignDock(c->buildings,c->orders->walkers,c->shipwrightOrders,
        c->orders->slotWalkers,(int32_t)*c->orders->currentWalkerId,walkerId,
        ResolveDock,&resolution);
    if(resolution.used){*c->shore->resultX=resolution.oldX;*c->shore->resultY=resolution.oldY;}
}

/* Complete42-instruction4BC670. The changed walker and freshly selected
 * walker used for slot removal deliberately remain separate native inputs. */
void UnitWarshipReturnToDock(const UnitCommandUiContext *c,int32_t id)
{
    const int32_t oldY=*c->shore->resultY,oldX=*c->shore->resultX;
    volatile WalkerQueryRecord *const w=&c->orders->walkers[id];
    w->actionState=WarshipActionSailing;
    const int32_t building=w->buildingId;
    const uint8_t size=c->buildings[building].size;
    const int32_t y=c->buildings[building].y,x=c->buildings[building].x;
    (void)MapWaterTileNextTo(c->shore,x,y,size);
    const uint16_t previousX=(uint16_t)w->x,targetX=(uint16_t)*c->shore->resultX;
    w->sourceX=(int16_t)previousX;
    const uint16_t previousY=(uint16_t)w->y,targetY=(uint16_t)*c->shore->resultY;
    w->sourceY=(int16_t)previousY;
    const int32_t walking=(int32_t)*c->orders->currentWalkerId;
    w->destinationX=(int16_t)targetX;w->destinationY=(int16_t)targetY;
    *c->shore->resultX=oldX;*c->shore->resultY=oldY;
    WalkerDetachSlotLink(c->orders->walkers,c->orders->slotWalkers,walking);
}

/* Complete75-instruction406C90, including its four native switch targets. */
PercentageScaleStatus UnitWarshipButton(const UnitCommandUiContext *c)
{
    if(*c->orders->commandLocked!=0)return PercentageScaleValue;
    const int32_t id=(int32_t)*c->panelWarshipId;*c->selectedWarshipId=(uint32_t)id;
    if(id<=0)return PercentageScaleValue;
    volatile WalkerQueryRecord *const w=&c->orders->walkers[id];
    const int32_t maximum=w->maximumHitPoints,value=w->hitPoints;
    const PercentageScaleResult percentage=ScaleValueToPercent(value,maximum);
    if(percentage.status!=PercentageScaleValue)return percentage.status;
    const uint8_t action=w->actionState;
    if((action==WarshipActionReturningToDock || action==WarshipActionDocked) && percentage.value<=15)return PercentageScaleValue;
    const uint32_t mode=*c->buttonParameter;
    if(mode==3 && (action==WarshipActionReturningToDock || action==WarshipActionDocked || percentage.value==100))return PercentageScaleValue;
    if(w->requestEventId>=0)return PercentageScaleValue;
    switch(mode){
    case 0:w->actionState=WarshipActionHoldingPosition;*c->warshipActive=1;*c->orders->redrawUnits=32;*c->orders->redrawCity=1;break;
    case 1:w->actionState=WarshipActionPatrolling;w->transportOrder15c=22;*c->warshipActive=1;*c->orders->redrawUnits=32;*c->orders->redrawCity=1;break;
    case 2:w->actionState=WarshipActionHunting;w->transportOrder15c=16;*c->warshipActive=0;Redraw(c);break;
    case 3:*c->warshipActive=0;UnitAssignDock((void *)c,id);*c->orders->redrawUnits=32;*c->orders->redrawCity=1;break;
    default:break;
    }
    return PercentageScaleValue;
}

/* Complete46-instruction406DE0. No selected-warship assignment occurs. */
PercentageScaleStatus UnitWarshipReturnButton(const UnitCommandUiContext *c)
{
    const int32_t id=(int32_t)*c->panelWarshipId;
    if(id<=0 || *c->orders->commandLocked!=0)return PercentageScaleValue;
    volatile WalkerQueryRecord *const w=&c->orders->walkers[id];
    const int32_t maximum=w->maximumHitPoints,value=w->hitPoints;
    const PercentageScaleResult p=ScaleValueToPercent(value,maximum);
    if(p.status!=PercentageScaleValue)return p.status;
    const uint8_t action=w->actionState;
    if((action==WarshipActionReturningToDock || action==WarshipActionDocked) && p.value<=15)return PercentageScaleValue;
    if(*c->buttonParameter==4 && ShipIsDocked(c->orders->walkers,c->buildings,id))return PercentageScaleValue;
    if(w->requestEventId>=0)return PercentageScaleValue;
    if(*c->buttonParameter==4){*c->warshipActive=0;UnitWarshipReturnToDock(c,id);}
    Redraw(c);return PercentageScaleValue;
}

/* Complete36-instruction4071C0; authenticated4-way table and15-byte mapper.
 * Unknown orders still invoke the same406720 algorithm with the old mode. */
void UnitLegionExit(const UnitCommandUiContext *c)
{
    if(*c->ordersOpen!=0){*c->ordersOpen=0;*c->orders->redrawCity=1;return;}
    if(*c->panelMode==4){
        if(*c->orders->commandLocked!=0)return;
        const uint32_t group=*c->activeFormationId;
        switch(c->orders->formations[group].movementMode){
        case FormationLayoutTightLine:case FormationLayoutTightLineTurned:*c->buttonParameter=0;break;
        case FormationLayoutLooseLine:case FormationLayoutLooseLineTurned:*c->buttonParameter=1;break;
        case FormationLayoutCharge:*c->buttonParameter=2;break;
        default:break;
        }
        UnitLegionOrderButton(c);
    }
    Redraw(c);
}

/* Complete Unit00084 C. Unlike the command buttons, there is no lock test. */
void UnitWarshipTargetInput(const UnitCommandUiContext *c)
{
    const int32_t id=(int32_t)*c->selectedWarshipId;
    if(id<=0){Redraw(c);return;}
    volatile WalkerQueryRecord *const w=&c->orders->walkers[id];
    if(w->requestEventId>=0 || w->actionState==WarshipActionWaitingAtWharf || *c->cursorEnabled==0){Redraw(c);return;}
    const int32_t target=FighterAtGridOffset(c->tileWalkers,CursorTile(c));
    if(target!=0){
        w->actionStateBefore6_7=w->actionState;w->actionState=WarshipActionAttackingShip;
        w->transportOrder15c=16;w->targetWalkerId=(int16_t)target;
        *c->orders->redrawUnits=1;*c->warshipActive=0;return;
    }
    const uint8_t action=w->actionState;
    switch(action){
    case WarshipActionHunting:case WarshipActionSailing:case WarshipActionEvading:case WarshipActionReturningToDock:
    case WarshipActionHoldingPosition:case WarshipActionPatrolling:case WarshipActionMovingToAttack:{
        const int32_t ty=*c->cursorY,tx=*c->cursorX,ay=w->y,ax=w->x;
        int32_t x,y;
        (void)LegionWaterFarthestOnLine(&c->orders->line,ax,ay,tx,ty,&x,&y);
        w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;
        if(action!=WarshipActionMovingToAttack){w->savedSourceX=w->destinationX;w->savedSourceY=w->destinationY;}
        WalkerDetachSlotLink(c->orders->walkers,c->orders->slotWalkers,id);
        if(action==WarshipActionMovingToAttack){*c->orders->redrawCity=1;return;}
        const uint8_t fresh=w->actionState;*c->orders->redrawCity=1;
        if(fresh==WarshipActionPatrolling){w->transportOrder15c=22;return;}
        if(fresh==WarshipActionHunting){w->transportOrder15c=16;*c->orders->redrawUnits=1;*c->warshipActive=0;}
        return;
    }
    default:return;
    }
}

static void TransportFinish(const UnitCommandUiContext *c)
{Redraw(c);*c->transportActive=0;}

/* Complete Unit00085 C. All route/embark/land changes reach real order and
 * route algorithms; the only non-normal return propagates native IDIV#DE. */
PercentageScaleStatus UnitTransportTargetInput(const UnitCommandUiContext *c)
{
    if(*c->orders->commandLocked!=0)return PercentageScaleValue;
    const int32_t id=(int32_t)*c->selectedTransportId;
    if(id<=0){Redraw(c);return PercentageScaleValue;}
    volatile WalkerQueryRecord *const w=&c->orders->walkers[id];
    if(w->actionState==TransportShipActionWaitingAtBuilding || *c->cursorEnabled==0){Redraw(c);return PercentageScaleValue;}
    if(*c->transportActive!=0){
        const uint32_t cursor=*c->cursorImage;
        if(cursor==*c->embarkImage)w->actionState=TransportShipActionSailingToLegion;
        if(cursor==*c->landImage)w->actionState=TransportShipActionSailingToLanding;
    }
    int32_t x,y;
    switch(w->actionState){
    case TransportShipActionMoving:case TransportShipActionSailingToDock:case TransportShipActionHoldingPosition:
        (void)LegionWaterFarthestOnLine(&c->orders->line,w->x,w->y,*c->cursorX,*c->cursorY,&x,&y);
        w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;
        WalkerDetachSlotLink(c->orders->walkers,c->orders->slotWalkers,id);
        *c->orders->redrawCity=1;return PercentageScaleValue;
    case TransportShipActionEvading:{
        (void)LegionWaterFarthestOnLine(&c->orders->line,w->x,w->y,*c->cursorX,*c->cursorY,&x,&y);
        w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;
        const UnitDirectionResult direction=UnitTargetDirection(w->x,w->y,x,y);
        if(direction.status!=PercentageScaleValue)return direction.status;
        w->direction=direction.direction;w->transportOrder15c=9;
        WalkerDetachSlotLink(c->orders->walkers,c->orders->slotWalkers,id);
        TransportFinish(c);return PercentageScaleValue;
    }
    case TransportShipActionSailingToLegion:{
        (void)LegionWaterFarthestOnLine(&c->orders->line,w->x,w->y,*c->cursorX,*c->cursorY,&x,&y);
        const int32_t group=FormationLegionAtGridOffset(c->tileWalkers,CursorTile(c));
        if(group==0){w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;}
        else{
            int32_t landX,landY;
            (void)UnitLandFarthestOnLine(&c->orders->line,*c->cursorX,*c->cursorY,x,y,&landX,&landY);
            if(FormationLegionMoveToNative(c->orders,landX,landY,group,0)){
                w->shipFormationId092=(uint8_t)group;
                w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;
                WalkerDetachSlotLink(c->orders->walkers,c->orders->slotWalkers,id);
            }
        }
        TransportFinish(c);return PercentageScaleValue;
    }
    case TransportShipActionSailingToLanding:
        if(w->transportState130==0)return PercentageScaleValue;
        if((c->orders->line.terrain[CursorTile(c)]&TerrainFlagWater)==0){
            (void)LegionWaterFarthestOnLine(&c->orders->line,w->x,w->y,*c->cursorX,*c->cursorY,&x,&y);
            w->destinationX=(int16_t)x;w->destinationY=(int16_t)y;
            w->shipLandingX=(int16_t)*c->cursorX;w->shipLandingY=(int16_t)*c->cursorY;
            WalkerDetachSlotLink(c->orders->walkers,c->orders->slotWalkers,id);
        }
        TransportFinish(c);return PercentageScaleValue;
    default:return PercentageScaleValue;
    }
}

/* Complete Unit00088 C: a fort hit is handled before the fighter order. */
void UnitLegionTargetInput(const UnitCommandUiContext *c)
{
    if(*c->orders->commandLocked!=0)return;
    if(*c->cursorEnabled!=0){
        const uint32_t tile=CursorTile(c),group=*c->activeFormationId;
        const NativeLegionRecord *const f=&c->orders->formations[group];
        if(f->deploymentStatus>=0 || f->cursedBySeth!=0)return;
        const int32_t building=FormationLegionAtBuilding(c->buildingGrid,c->buildings,(int32_t)tile);
        const int32_t actor=FighterAtGridOffset(c->tileWalkers,tile);
        const int32_t freshGroup=(int32_t)*c->activeFormationId;
        if(building!=0 && building==freshGroup){FormationLegionToStandardNative(c->orders,freshGroup,14);Redraw(c);return;}
        int32_t tag=-1;const uint8_t kind=c->orders->walkers[actor].type;
        if(kind!=EnemyTransport && kind!=EgyptianTransport && kind!=EnemyWarship && kind!=EgyptianWarship)tag=c->orders->walkers[actor].formationId60;
        const int32_t y=*c->cursorY,x=*c->cursorX;
        if(actor!=0)(void)FormationLegionAttackNearNative(c->orders,x,y,freshGroup,(uint32_t)tag);
        else (void)FormationLegionMoveToNative(c->orders,x,y,freshGroup,0);
        (void)NativeReturnZero0047d350();
    }
    Redraw(c);
}

/* Complete Unit00089 C, preserving its separate no-selection finish path. */
void UnitLegionFortInput(const UnitCommandUiContext *c)
{
    if(*c->orders->commandLocked!=0)return;
    if(*c->cursorEnabled!=0){
        const uint32_t tile=CursorTile(c),group=*c->activeFormationId;
        const NativeLegionRecord *const f=&c->orders->formations[group];
        if(f->deploymentStatus>=0 || f->cursedBySeth!=0)return;
        const int32_t building=FormationLegionAtBuilding(c->buildingGrid,c->buildings,(int32_t)tile);
        const int32_t freshGroup=(int32_t)*c->activeFormationId;
        if(building!=0 && building==freshGroup){FormationLegionToStandardNative(c->orders,freshGroup,14);Redraw(c);return;}
        const int32_t x=*c->cursorX,y=*c->cursorY;
        (void)FormationLegionReturnToFortNative(c->orders,x,y,freshGroup);
        (void)NativeReturnZero0047d350();
    }
    Redraw(c);
}
