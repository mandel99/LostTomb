#include "military/LegionOrders.h"
#include "walker/WalkerMotionIds.h"
#include "scenario/PlayerRecord.h"
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"
#include "core/StaticObjects.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"
#include "military/FormationIds.h"
#include "walker/WalkerTypeIds.h"

#include <stddef.h>

_Static_assert(sizeof(NativeLegionRecord) == 0x90 &&
    offsetof(NativeLegionRecord, maximumWalkers) == 0x29 &&
    offsetof(NativeLegionRecord, memberIds) == 0x08 &&
    offsetof(NativeLegionRecord, movementMode) == 0x2a &&
    offsetof(NativeLegionRecord, monthsDeployed) == 0x2c &&
    offsetof(NativeLegionRecord, x) == 0x2e &&
    offsetof(NativeLegionRecord, destinationX) == 0x3a &&
    offsetof(NativeLegionRecord, destinationBuildingId) == 0x3e &&
    offsetof(NativeLegionRecord, kind) == 0x42 &&
    offsetof(NativeLegionRecord, recruitType) == 0x46 &&
    offsetof(NativeLegionRecord, recentFight) == 0x50 &&
    offsetof(NativeLegionRecord, missileFired) == 0x5c &&
    offsetof(NativeLegionRecord, missileAttackTimeout) == 0x5e &&
    offsetof(NativeLegionRecord, previousMovementMode) == 0x62 &&
    offsetof(NativeLegionRecord, cursedBySeth) == 0x64 &&
    offsetof(NativeLegionRecord, monthsLowMorale) == 0x66 &&
    offsetof(NativeLegionRecord, herdKind) == 0x69 &&
    offsetof(NativeLegionRecord, monthsVeryLowMorale) == 0x73 &&
    offsetof(NativeLegionRecord, deploymentStatus) == 0x82,
    "native legion record layout");

_Static_assert(offsetof(WalkerQueryRecord, actionState) == 0x38 &&
    offsetof(WalkerQueryRecord, formationId60) == 0x60,
    "walker fields read by the legion natives");

enum {
    LegionGridStride = 228, 
    RouteAnyTile = -2, RouteLandAnyTile = -1, RouteLandTileLimit = 600,
    EnemyStartDistance = 10000, EnemyMoveRings = 10,
    TerrainBlockedLow = 0x4, TerrainBlockedHigh = 0x1200
};

/* Buildings an invading army never chooses as its destination. */
static int32_t IsIgnoredEnemyTarget(int32_t type)
{
    return type == MissionPost || type == NativeHut || type == NativeMeeting || type == NativeCrops || type == StorageYard ||
        type == StorageYardUp || type == Fort;
}

/* Complete C translation of Pharaoh.exe 0x004BA690. */
void FormationSetEnemyDestination(const LegionNativeContext *c,
    int32_t formationId)
{
    NativeLegionRecord *f = &c->formations[formationId];
    const uint32_t player = *c->currentPlayer * (uint32_t)sizeof(ScenarioPlayerRuntime);
    const int32_t meetingX = *(const int32_t *)((const uint8_t *)c->playerMeetingX + player);
    const int32_t meetingY = *(const int32_t *)((const uint8_t *)c->playerMeetingY + player);
    int32_t bestId = 0, best = EnemyStartDistance;
    c->buildRouting(c->userData, f->x, f->y, RouteAnyTile, RouteAnyTile);
    for (int32_t id = 1; id < BuildingRecordCount; ++id) {
        const BuildingTypeRecord *b = &c->buildings[id];
        int32_t dx, dy, distance;
        if (b->state != BuildingStateInUse || IsIgnoredEnemyTarget(b->buildingType) ||
            c->routingDistance[b->gridOffset] <= 0)
            continue;
        dx = meetingX > b->x ? meetingX - b->x : (meetingX < b->x ? b->x - meetingX : 0);
        *c->targetDistanceX = dx;
        dy = meetingY > b->y ? meetingY - b->y : (meetingY < b->y ? b->y - meetingY : 0);
        *c->targetDistanceY = dy;
        distance = dx >= dy ? dx : dy;
        if (distance < best) {
            bestId = id;
            best = distance;
        }
    }
    if (bestId > 0) {
        f->destinationX = c->buildings[bestId].x;
        f->destinationY = c->buildings[bestId].y;
        f->destinationBuildingId = (int16_t)bestId;
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA7E0: the free spot for a
   whole formation nearest to (x, y), searched in rings of up to 10 tiles. */
int32_t FormationEnemyMoveTo(const LegionNativeContext *c,
    int32_t formationId, int32_t x, int32_t y)
{
    const NativeLegionRecord *f = &c->formations[formationId];
    const int32_t count = f->memberCount;
    const FormationLayoutSpot *spots =
        &c->layouts[f->movementMode * LegionWalkerCount];
    const int32_t first = spots[0].x + spots[0].y * LegionGridStride;
    c->moveOffsets[0] = 0;
    for (int32_t i = 1; i < count; ++i)
        c->moveOffsets[i] = spots[i].x + spots[i].y * LegionGridStride - first;
    c->routeLand(c->userData, x, y, RouteLandAnyTile, RouteLandAnyTile, 0, RouteLandTileLimit);
    for (int32_t ring = 0; ring <= EnemyMoveRings; ++ring) {
        int32_t xMin = x - ring, xMax = x + ring, yMin = y - ring, yMax = y + ring;
        if (xMin < 0) xMin = 0;
        if (yMin < 0) yMin = 0;
        if (xMax >= *c->mapWidth) xMax = *c->mapWidth - 1;
        if (yMax >= *c->mapHeight) yMax = *c->mapHeight - 1;
        for (int32_t yy = yMin; yy <= yMax; ++yy) {
            const int32_t row = *c->gridOrigin + yy * LegionGridStride;
            for (int32_t xx = xMin; xx <= xMax; ++xx) {
                int32_t k = 0;
                for (; k < count; ++k) {
                    const int32_t grid = row + xx + c->moveOffsets[k];
                    const uint32_t terrain = c->terrain[grid];
                    const int32_t walker = c->walkerGrid[grid];
                    if ((terrain & TerrainBlockedLow) || (terrain & TerrainBlockedHigh) ||
                        c->routingDistance[grid] <= 0)
                        break;
                    if (walker != 0 && c->walkers[walker].formationId60 != formationId)
                        break;
                }
                if (k >= count) {
                    *c->resultX = xx;
                    *c->resultY = yy;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B76B0. */
void FormationUpdateRecruitType(const LegionNativeContext *c,
    int32_t buildingId)
{
    const BuildingTypeRecord *fort = &c->buildings[buildingId];
    NativeLegionRecord *legion = &c->formations[fort->formationId];
    int32_t excess;
    legion->recruitType = LegionRecruitNone;
    if (legion->deploymentBlocked == 0 || legion->cursedBySeth != 0)
        return;
    if (legion->memberCount == legion->maximumWalkers)
        return;
    if (legion->memberCount < legion->maximumWalkers) {
        if (fort->subtype == Charioteer) legion->recruitType = LegionRecruitCharioteers;
        if (fort->subtype == Archer) legion->recruitType = LegionRecruitArchers;
        if (fort->subtype == Infantry) legion->recruitType = LegionRecruitInfantry;
        return;
    }
    excess = (int32_t)legion->memberCount - legion->maximumWalkers;
    for (int32_t index = LegionWalkerCount - 1; index >= 0; --index) {
        const int32_t walkerId = legion->memberIds[index];
        if (walkerId > 0) {
            c->walkers[walkerId].actionState = SoldierActionDismissed;
            if (--excess < 1)
                break;
        }
    }
    c->calculateFigures(c->userData);
}

/* Shared original morale algorithm; retain intermediate WORD publication. */
static void FormationMoraleApply(int16_t kind,int16_t trained,uint8_t subtype,
    volatile int16_t *value,int16_t delta)
{
    int32_t maximum;
    if(kind==Charioteer)maximum=trained!=0?100:80;
    else if(kind==KingdomSoldier)maximum=100;
    else if(kind==Infantry||kind==Archer)maximum=trained!=0?80:60;
    else maximum=subtype==Charioteer?80:70;
    *value=(int16_t)((uint16_t)*value+(uint16_t)delta);
    if(*value>maximum)*value=(int16_t)maximum;
    if(*value<0)*value=0;
}

void FormationChangeMorale(LegionOrderState *state,
    int32_t formationId,int16_t delta)
{
    if(formationId==0)return;
    LegionOrderFormation *f=&state->formations[(uint32_t)formationId];
    FormationMoraleApply(f->kind,f->hasMilitaryTraining,f->subtype,&f->morale,delta);
}

__declspec(noinline) void FormationChangeMoraleNative(NativeLegionRecord *formations,
    int32_t formationId,int16_t delta)
{
    if(formationId==0)return;
    NativeLegionRecord *f=&formations[formationId];
    FormationMoraleApply(f->strengthClass,f->hasMilitaryTraining,f->enemyType,&f->morale,delta);
}

static void FormationsChangeMoraleByKind(NativeLegionRecord *formations,
    int16_t delta, uint8_t requireKind)
{
    for (int32_t formationId = 1; formationId <= NativeLegionCount; ++formationId) {
        const NativeLegionRecord *formation = &formations[formationId];
        if (formation->state == FormationStateInUse && formation->herdKind == 0u &&
            (uint8_t)(formation->kind != 0u) == requireKind)
            FormationChangeMoraleNative(formations, formationId, delta);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B7C00. */
__declspec(noinline) void ActiveNonherdFormationsWithKindChangeMorale(
    NativeLegionRecord *formations, int16_t delta)
{
    FormationsChangeMoraleByKind(formations, delta, 1u);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B7C40. */
__declspec(noinline) void ActiveNonherdFormationsWithoutKindChangeMorale(
    NativeLegionRecord *formations, int16_t delta)
{
    FormationsChangeMoraleByKind(formations, delta, 0u);
}

/* Complete C translation of Pharaoh.exe 0x004B79F0 over formation records 1..49. */
void FormationUpdateMonthlyMoraleDeployed(NativeLegionRecord *formations)
{
    for (int32_t formationId = 1; formationId <= NativeLegionCount; ++formationId) {
        NativeLegionRecord *formation = &formations[formationId];
        int16_t ally, enemy;
        if (formation->state != FormationStateInUse || formation->herdKind != 0u)
            continue;
        if (formation->kind == 0u) {
            ally = 10; enemy = -10;
        } else {
            if (formation->deploymentBlocked != 0u || formation->deploymentStatus >= 0)
                continue;
            ally = -10; enemy = 10;
        }
        if (formation->monthsDeployed <= 20 && formation->monthsLowMorale == 0u &&
            formation->monthsVeryLowMorale == 0u) {
            ActiveNonherdFormationsWithKindChangeMorale(formations, ally);
            ActiveNonherdFormationsWithoutKindChangeMorale(formations, enemy);
        }
        if (formation->monthsDeployed <= 10)
            ++formation->monthsVeryLowMorale;
        else if (formation->monthsDeployed <= 20)
            ++formation->monthsLowMorale;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B8B20. The first
 * element is native formation record 1; only the six player legions update.
 * The counts are the current player's 0x00EA5EA4 (enemies), 0x00EA5C9C and
 * 0x00EA5F98 (rioters, attacking natives) and the global 0x00D0563C. */
void FormationLegionUpdate(
    NativeLegionRecord legions[6],
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t enemies, int32_t rioters, int32_t attackingNatives,
    int32_t enemyFormations)
{
    for (int32_t legionId = 0; legionId < 6; ++legionId) {
        NativeLegionRecord *const legion = &legions[legionId];
        if (legion->state != FormationStateInUse || legion->kind == 0u) continue;

        if (legion->cursedBySeth != 0) --legion->cursedBySeth;
        if (legion->missileFired != 0) --legion->missileFired;
        if (legion->missileAttackTimeout != 0)
            --legion->missileAttackTimeout;
        if (legion->recentFight != 0) --legion->recentFight;

        if (enemies < 1) {
            legion->recentFight = 0;
            legion->missileAttackTimeout = 0;
            legion->missileFired = 0;
        }
        for (int32_t member = 0; member < LegionWalkerCount;
             ++member) {
            if (walkers[legion->memberIds[member]].actionState == WalkerActionFighting)
                legion->recentFight = 6;
        }

        if (legion->monthsVeryLowMorale == 0u &&
            legion->monthsLowMorale == 0u) {
            if (legion->movementMode != FormationLayoutMopUp) continue;
            if (rioters + attackingNatives + enemyFormations < 1) {
                legion->movementMode = legion->previousMovementMode;
                continue;
            }
            for (int32_t member = 0; member < LegionWalkerCount;
                 ++member) {
                const int32_t walkerId = legion->memberIds[member];
                if (walkerId > 0 && walkers[walkerId].actionState != WalkerActionFighting &&
                    walkers[walkerId].actionState != WalkerActionDying) {
                    walkers[walkerId].actionState = SoldierActionMoppingUp;
                }
            }
        } else {
            for (int32_t member = 0; member < LegionWalkerCount;
                 ++member) {
                const int32_t walkerId = legion->memberIds[member];
                const uint8_t action = walkers[walkerId].actionState;
                if (action != WalkerActionFighting && action != WalkerActionDying &&
                    action != SoldierActionRetreating) {
                    walkers[walkerId].actionState = SoldierActionRetreating;
                    WalkerDetachSlotLink(
                        walkers, slotWalkers, walkerId);
                }
            }
        }
    }
}

static volatile uint8_t *OrderWalkerField(
    const LegionOrderWalkerFields *v,uint32_t id,size_t offset)
{
    return (volatile uint8_t *)(uintptr_t)((uintptr_t)v->base+
        (uint32_t)(id*(uint32_t)v->stride)+(uint32_t)offset);
}

/* One existing00406720 algorithm, now shared by concrete borrowed layouts.
 * Native WORD/BYTE/DWORD publications and the cached/current walker phases
 * follow the complete MenuGroupSelection C; no second order algorithm exists. */
void LegionOrderButtonBorrowed(const LegionOrderBorrowedState *s)
{
    const LegionOrderFormationFields *const f=&s->formation;
    const LegionOrderWalkerFields *const w=&s->walkers;
    if(*f->availability>=0 || *s->commandLocked!=0)return;
    uint32_t mode=*s->buttonParameter;
    int16_t order;
    if(mode==3){order=*f->order;if(order!=FormationLayoutMopUp)*f->previousOrder=order;}
    if(*f->kind==Charioteer &&
        *OrderWalkerField(w,(uint32_t)(int32_t)f->walkers[0],w->actionState)==19 && mode!=1){
        uint32_t selected=*s->currentWalkerId;
        for(uint32_t i=0;i<LegionWalkerCount;++i){
            const int32_t id=f->walkers[i];if(id==0)break;
            const uint32_t index=(uint32_t)id;
            if(*OrderWalkerField(w,index,w->actionState)==4 ||
                *f->disabled!=0 || *f->orderMode>1)continue;
            if(*f->orderMode==1){
                if(s->formationId!=0)
                    FormationMoraleApply(*f->kind,*f->hasMilitaryTraining,*f->subtype,f->morale,10);
                selected=*s->currentWalkerId;
            }
            *OrderWalkerField(w,index,w->state)=0;
            *(volatile uint32_t *)OrderWalkerField(w,index,w->route)=0;
            *(volatile int32_t *)OrderWalkerField(w,index,w->targetX)=
                *(volatile int16_t *)OrderWalkerField(w,index,w->x);
            *(volatile int32_t *)OrderWalkerField(w,index,w->targetY)=
                *(volatile int16_t *)OrderWalkerField(w,index,w->y);
            *OrderWalkerField(w,index,w->actionState)=12;
            *OrderWalkerField(w,selected,w->animationFrame)=0;
            mode=*s->buttonParameter;
        }
    }
    switch(mode){
    case 0:*f->order=*f->alternateOrder!=0?FormationLayoutTightLineTurned:FormationLayoutTightLine;(void)NativeReturnZero0047d350();break;
    case 1:
        if(*f->kind==Charioteer){
            if(*f->moveOrderActive==0){order=*f->order;if(order!=FormationLayoutColumn)*f->resumeOrder=order;*f->order=FormationLayoutColumn;}
        }else *f->order=*f->alternateOrder!=0?FormationLayoutLooseLineTurned:FormationLayoutLooseLine;
        (void)NativeReturnZero0047d350();break;
    case 2:*f->order=FormationLayoutCharge;(void)NativeReturnZero0047d350();break;
    case 3:*f->order=FormationLayoutMopUp;(void)NativeReturnZero0047d350();break;
    default:break;
    }
    *s->activeFormationId=s->formationId;order=*f->order;
    if(order==FormationLayoutMopUp){*f->task=UINT32_MAX;*s->sidebarUpdateCode=1;*s->redrawRequested=1;return;}
    if(order==FormationLayoutColumn){*f->task=UINT32_MAX;*s->sidebarUpdateCode=0x49;*s->redrawRequested=1;return;}
    if(*f->moveOrderActive!=0){*s->sidebarUpdateCode=9;if(*s->buttonParameter!=1)*s->sidebarUpdateCode=0x1e;}
    else *s->sidebarUpdateCode=0x1e;
    *s->redrawRequested=1;*f->task=UINT32_MAX;
}

static LegionOrderBorrowedState NormalizedOrderState(
    LegionOrderState *state,uint32_t formation)
{
    LegionOrderFormation *const f=&state->formations[formation];
    const LegionOrderBorrowedState borrowed={
        formation,
        {&f->kind,f->walkers,&f->hasMilitaryTraining,&f->order,&f->morale,&f->previousOrder,
            &f->resumeOrder,&f->moveOrderActive,&f->availability,&f->orderMode,&f->subtype,
            &f->disabled,&f->alternateOrder,&f->task},
        {(uint8_t *)(void *)state->walkers,sizeof(*state->walkers),
            offsetof(LegionOrderWalker,state),offsetof(LegionOrderWalker,animationFrame),
            offsetof(LegionOrderWalker,x),offsetof(LegionOrderWalker,y),
            offsetof(LegionOrderWalker,actionState),offsetof(LegionOrderWalker,route),
            offsetof(LegionOrderWalker,targetX),offsetof(LegionOrderWalker,targetY)},
        &state->buttonParameter,&state->currentWalkerId,&state->activeFormationId,
        &state->commandLocked,&state->sidebarUpdateCode,&state->redrawRequested};
    return borrowed;
}

void LegionOrderButton(LegionOrderState *state)
{
    const LegionOrderBorrowedState borrowed=
        NormalizedOrderState(state,state->selectedFormationId);
    LegionOrderButtonBorrowed(&borrowed);
}

/* One existing00407110 algorithm shared by normalized and actual fields. */
void LegionOrderToggleBorrowed(const LegionToggleBorrowedState *state)
{
    if (*state->commandLocked != 0u) return;
    *state->alternateOrder = (uint8_t)(1u - *state->alternateOrder);
    switch (*state->chosenOrder) {
        case FormationLayoutTightLine:
        case FormationLayoutTightLineTurned:
            *state->buttonParameter = 0;
            break;
        case FormationLayoutLooseLine:
        case FormationLayoutLooseLineTurned:
            *state->buttonParameter = 1;
            break;
        case FormationLayoutCharge:
            *state->buttonParameter = 2;
            break;
        default:
            break;
    }
    if (*state->secondaryButtonParameter == 1u) {
        *state->selectedFormationId = state->previousFormationId;
        LegionOrderButtonBorrowed(state->previousButton);
    }
}

/* Complete C translation of Pharaoh.exe 0x00407110; logical model API kept. */
void LegionOrderToggle(LegionOrderState *state)
{
    const uint32_t previous=state->activeFormationId,current=state->selectedFormationId;
    const uint32_t chosen=previous==0u||previous!=current?current:previous;
    if(state->commandLocked!=0u)return;
    LegionOrderFormation *const f=&state->formations[chosen];
    LegionOrderBorrowedState previousButton;
    const LegionOrderBorrowedState *previousFields=NULL;
    if(state->commandLocked==0u&&state->secondaryButtonParameter==1u) {
        previousButton=NormalizedOrderState(state,previous);
        previousFields=&previousButton;
    }
    const LegionToggleBorrowedState borrowed={previous,&state->commandLocked,
        &f->alternateOrder,&f->order,&state->buttonParameter,&state->selectedFormationId,
        &state->secondaryButtonParameter,previousFields};
    LegionOrderToggleBorrowed(&borrowed);
}

/* Complete C translation of Pharaoh.exe 0x004B8080. */
void LegionsSetMaxWalkers(NativeLegionRecord *legions)
{
    int32_t index;
    for (index = 0; index < NativeLegionCount; ++index) {
        NativeLegionRecord *legion = &legions[index];
        if (legion->state == FormationStateInUse && legion->kind != 0u)
            legion->maximumWalkers = 16u;
    }
}
