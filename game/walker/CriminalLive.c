#include "walker/CriminalLive.h"
#include "walker/WalkerActionIds.h"
#include "building/BuildingTypeIds.h"
#include "scenario/PlayerRecord.h"
#include "core/PercentageAdjust.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,moneyValue)==0xb8 && offsetof(BuildingTypeRecord,roadAccessX)==0x26 &&
    offsetof(WalkerQueryRecord,criminalTargetId)==0x5e, "thief fields");

enum { ThiefFrames = 12, LurkTicks = 40, UnseenTheftTicks = 10, UnseenTheftAmount = 100,
    Arrived = 8, Blocked = 9, Lost = 10,  
    SavingsTheftWarning = 0x67, PalaceTheftWarning = 0xc5, TreasuryTheftWarning = 0xc6,
    StorehouseTheftWarning = 0x66, UnseenTheftWarning = 0xcb };

static const int32_t ThiefStealPercent[5] = { 3, 6, 9, 12, 15 };

static void AddPlayer(int32_t *cell, int32_t delta)
{
    *cell += delta;
}

static ScenarioPlayerRuntime *CurrentPlayer(const ThiefLive *c)
{
    return (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
}

static void CountRobbery(const ThiefLive *c, ScenarioPlayerRuntime *p, int32_t amount)
{
    *c->moneyPopup = 1;
    p->robberyCount = (int16_t)(p->robberyCount + 1);
    AddPlayer(&p->crimeLevel, 1);
    AddPlayer(&p->stolenAmountTotal, amount);
    AddPlayer(&p->stolenAmountCurrentYear, amount);
}

/* Native kills the thief after any arrival; only a theft with a non-zero amount counts. */
static void ThiefRob(const ThiefLive *c, int32_t buildingId)
{
    const BuildingTypeRecord *b = &c->buildings[buildingId];
    int32_t percent = ThiefStealPercent[*c->difficulty], amount;
    ScenarioPlayerRuntime *p;
    if (buildingId == 0 || b->state != BuildingStateInUse) return;
    if (BuildingIsMansion(c->buildings, buildingId)) {
        p = CurrentPlayer(c);
        amount = AdjustByPercentage(p->personalSavings, percent);
        if (amount == 0) return;
        AddPlayer(&p->crimeLevel, 1);
        AddPlayer(&p->personalSavings, -amount);
        AddPlayer(&p->savingsLost, amount);
        c->postWarning(c->userData, SavingsTheftWarning, 0, 0);
    } else {
        if (!BuildingStoresTreasuryFunds(c->buildings, buildingId)) return;
        amount = AdjustByPercentage((int32_t)b->moneyValue, percent);
        if (amount == 0) return;
        c->refreshMoneyValues(c->userData);
        p = CurrentPlayer(c);
        CountRobbery(c, p, amount);
        AddPlayer(&p->treasury, -amount);
        switch (b->buildingType) {
        case VillagePalace: case TownPalace: case TaxCollector: case TaxCollectorUp:
            c->postWarning(c->userData, PalaceTheftWarning, 0, 0); break;
        case Courthouse: c->postWarning(c->userData, TreasuryTheftWarning, 0, 0); break;
        case VillagePalaceUp: case TownPalaceUp: case CityPalace:
            c->postWarning(c->userData, StorehouseTheftWarning, 0, 0); break;
        default: break;
        }
    }
    CurrentPlayer(c)->walkerContactCounter += 1u;
}

void WalkerThiefActionLive(const ThiefLive *c)
{
    int32_t id = *c->currentWalker, speed, target, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    const BuildingTypeRecord *b;
    ScenarioPlayerRuntime *p;
    w->terrainUsage = TerrainUsageRoads;
    w->cartImageId = 0;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    if (++w->animationFrame >= ThiefFrames) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionDying: c->corpseTick(c->userData, id); break;
    case WalkerActionFighting: c->melee(c->userData, id); break;
    case CriminalActionLurking:
        if (++w->waitTicks <= LurkTicks) break;
        target = c->findTarget(c->userData, id);
        w = &c->walkers[*c->currentWalker];
        if (target == 0) { w->state = WalkerStateDead; break; }
        b = &c->buildings[target];
        w->actionState = CriminalActionGoingToTarget;
        w->destinationX = b->roadAccessX;
        w->destinationY = b->roadAccessY;
        w->criminalTargetId = (int16_t)target;
        w->waitTicks = 0;
        break;
    case CriminalActionGoingToTarget:
        c->moveTicks(c->userData, id, speed * 2);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == Arrived) {
            ThiefRob(c, w->criminalTargetId);
            w = &c->walkers[*c->currentWalker];
            w->state = WalkerStateDead;
        } else if (w->direction == Blocked || w->direction == Lost) {
            w->state = WalkerStateDead;
        }
        break;
    case CriminalActionUnseenTheft:
        if (++w->waitTicks <= UnseenTheftTicks) break;
        p = CurrentPlayer(c);
        CountRobbery(c, p, UnseenTheftAmount);
        c->postWarning(c->userData, UnseenTheftWarning, 0, 0);
        w = &c->walkers[*c->currentWalker];
        w->state = WalkerStateDead;
        break;
    default:
        w->actionState = CriminalActionLurking;
        RandomGeneratorAdvance(&c->random);
        w->waitTicks = (int16_t)(c->random.values->random1_15Bit % 10u);
        break;
    }
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += 8;
    if (w->actionState == WalkerActionDying)
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
}

enum { RobberTerrainUsage = 3,
    PyramidType = 0xb7, MausoleumType = 0xde, SmallTombType = 0xe5, MediumTombType = 0xea,
    LargeTombType = 0xeb, GrandTombType = 0xec, MonumentFinished = -1,
    TombRobbedWarning = 0xfb, MausoleumRobbedWarning = 0xfc, MonumentSiteRobbedWarning = 0xfd,
    RobberCaughtWarning = 0xfe };

static const int32_t TombRobberKingdomPenalty[5] = { -2, -4, -6, -8, -10 };

static int32_t IsRoyalTomb(int32_t type)
{
    return type == SmallTombType || type == LargeTombType || type == GrandTombType || type == MediumTombType;
}

/* The robbery counts even for a building that is no monument, then without a penalty. */
static void TombRobberRob(const TombRobberLive *c, int32_t buildingId)
{
    const BuildingTypeRecord *b = &c->buildings[buildingId];
    int32_t type, penalty = 0;
    ScenarioPlayerRuntime *p;
    if (buildingId == 0 || b->state != BuildingStateInUse) return;
    type = b->buildingType;
    if (type == MausoleumType && b->runtimeValue016 == MonumentFinished) {
        c->postWarning(c->userData, MausoleumRobbedWarning, 0, 0);
        penalty = TombRobberKingdomPenalty[*c->difficulty];
    } else if (IsRoyalTomb(type) && b->runtimeValue016 == MonumentFinished) {
        c->postWarning(c->userData, TombRobbedWarning, 0, 0);
        penalty = TombRobberKingdomPenalty[*c->difficulty];
    } else if (type == PyramidType || type == MausoleumType || IsRoyalTomb(type)) {
        c->postWarning(c->userData, MonumentSiteRobbedWarning, 0, 0);
        c->consumeResource(c->userData);
        penalty = TombRobberKingdomPenalty[*c->difficulty] / 2;
    }
    p = (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
    p->robberyCount = (int16_t)(p->robberyCount + 1);
    AddPlayer(&p->crimeLevel, 1);
    p->walkerContactCounter += 1u;
    c->changeKingdom(c->userData, penalty);
}

static void TombRobberEntry(const TombRobberLive *c, int32_t buildingId, int32_t *x, int32_t *y)
{
    switch (c->buildings[buildingId].buildingType) {
    case MausoleumType: c->mausoleumEntry(c->userData, buildingId, x, y); break;
    case PyramidType: c->pyramidEntry(c->userData, buildingId, x, y); break;
    case SmallTombType: c->smallTombEntry(c->userData, buildingId, x, y); break;
    case MediumTombType: c->mediumTombEntry(c->userData, buildingId, x, y); break;
    case LargeTombType: c->largeTombEntry(c->userData, buildingId, x, y); break;
    case GrandTombType: c->grandTombEntry(c->userData, buildingId, x, y); break;
    default: break;
    }
}

void WalkerTombRobberActionLive(const TombRobberLive *c)
{
    int32_t id = *c->currentWalker, speed, target, direction, x, y;
    WalkerQueryRecord *w = &c->walkers[id];
    w->terrainUsage = RobberTerrainUsage;
    w->cartImageId = 0;
    speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    if (++w->animationFrame >= ThiefFrames) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionDying:
        c->corpseTick(c->userData, id);
        w = &c->walkers[*c->currentWalker];
        if (w->state == WalkerStateDead && w->combatValue090 > 0) {
            c->changeKingdom(c->userData, 1);
            c->postWarning(c->userData, RobberCaughtWarning, 0, 0);
        }
        break;
    case WalkerActionFighting: c->melee(c->userData, id); break;
    case TombRobberActionLurking:
        if (++w->waitTicks <= LurkTicks) break;
        target = c->findTarget(c->userData, id);
        w = &c->walkers[*c->currentWalker];
        if (target == 0) { w->state = WalkerStateDead; break; }
        x = y = 0;
        w->actionState = TombRobberActionGoingToTarget;
        w->criminalTargetId = (int16_t)target;
        TombRobberEntry(c, target, &x, &y);
        w = &c->walkers[*c->currentWalker];
        w->destinationX = (int16_t)x;
        w->destinationY = (int16_t)y;
        w->waitTicks = 0;
        break;
    case TombRobberActionGoingToTarget:
        c->moveTicks(c->userData, id, speed * 2);
        w = &c->walkers[*c->currentWalker];
        if (w->direction == Arrived) {
            TombRobberRob(c, w->criminalTargetId);
            w = &c->walkers[*c->currentWalker];
            w->state = WalkerStateDead;
        } else if (w->direction == Blocked || w->direction == Lost) {
            w->state = WalkerStateDead;
        }
        break;
    default:
        w->actionState = TombRobberActionLurking;
        RandomGeneratorAdvance(&c->random);
        w->waitTicks = (int16_t)(c->random.values->random1_15Bit % 10u);
        break;
    }
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += 8;
    if (w->actionState == WalkerActionDying)
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    else
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
}
