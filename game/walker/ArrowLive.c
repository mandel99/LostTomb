#include "walker/ArrowLive.h"
#include "walker/WalkerTypeIds.h"
#include "military/FormationIds.h"
#include "map/OrientationIds.h"
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerStateIds.h"

enum { ArrowMaxTicks = 120,   MaxDefense = 20,
    ArrowGroup = 270 /* 0x00F56424 */ };

typedef struct ArrowKind {
    int32_t hitSound;
    int32_t missSound;      /* 0: a miss is silent */
    int32_t imageOffset;
    int32_t enemy;           /* hits player walkers and tells their formation who shot */
} ArrowKind;

static const ArrowKind PlayerArrow = {15, 14, 32, 0};
static const ArrowKind EnemyArrow = {11, 0, 16, 1};

static const WalkerTypeProperties *TypeStats(const ArrowLive *c, int32_t type)
{
    return WalkerTypeStatsRow(c->walkerTypeStats, type);
}

static void ArrowHit(const ArrowLive *c, const ArrowKind *k, int32_t target)
{
    WalkerQueryRecord *t = &c->walkers[target];
    const int32_t formation = t->formationIndex;
    NativeLegionRecord *f = &c->formations[formation];
    const int32_t bonus = t->owner == (uint32_t)*c->currentPlayer ? (f->strength + 10) / 20 : 0;
    const int32_t maxDamage = TypeStats(c, t->type)->maximumDamage;
    const int32_t attack = TypeStats(c, c->walkers[*c->currentWalker].type)->missileAttack;
    int32_t defense = TypeStats(c, t->type)->missileDefense + bonus, damage = 0, total;

    if (defense >= MaxDefense) defense = MaxDefense;
    if (f->layoutActive05a && f->strengthClass >= Archer) {
        if (f->strengthClass <= Infantry) {
            if (!c->facingAway(c->userData, (int8_t)t->attackDirection, f->direction)) defense -= 4;
            else if (f->movementMode >= FormationLayoutLooseLine && f->movementMode <= FormationLayoutLooseLineTurned) defense += 4;
            else if (f->movementMode == FormationLayoutMopUp) defense -= 2;
        } else if (f->strengthClass == Charioteer) {
            if (!c->facingAway(c->userData, (int8_t)t->attackDirection, f->direction)) defense -= 4;
            else if (f->movementMode == FormationLayoutMopUp) defense -= 2;
        }
    }
    if (defense < 0) defense = 0;
    if (defense > MaxDefense) defense = MaxDefense;
    if (attack) {
        damage = (30 - defense) / 20 * attack;
        if (damage < 0) damage = 0;
    }
    total = t->damage + damage;
    if (total > maxDamage) {
        t->damage = (uint8_t)(maxDamage + 1);
        t->actionState = WalkerActionDying;
        t->waitTicks = 0;
        c->die(c->userData, target);
        c->contactLoss(c->userData, formation);
    } else {
        t->damage = (uint8_t)total;
    }
    if (k->enemy) {
        WalkerQueryRecord *w = &c->walkers[*c->currentWalker];
        w->state = WalkerStateDead;
        if (formation) {
            f->missileAttackTimeout = 6;
            f->missileAttackFormationId = c->walkers[w->ownerWalkerId].formationIndex;
        }
    }
    c->playSound(c->userData, k->hitSound);
}

static void ArrowAction(const ArrowLive *c, const ArrowKind *k)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    int32_t hit, target, direction;

    w->useCrossCountry = 1;
    if ((int8_t)++w->progressOnTile > ArrowMaxTicks) w->state = WalkerStateDead;
    hit = c->moveCrossCountry(c->userData, id, 4);
    target = k->enemy ? c->findPlayerWalker(c->userData, *c->currentWalker)
                      : c->findInvader(c->userData, *c->currentWalker);
    if (target) {
        ArrowHit(c, k, target);
        c->walkers[*c->currentWalker].state = WalkerStateDead;
    } else if (hit) {
        c->walkers[*c->currentWalker].state = WalkerStateDead;
        if (k->missSound) c->playSound(c->userData, k->missSound);
    }
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation * 2;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 16;
        *c->imageDirection = direction;
    }
    w->imageId = c->imageGroups[ArrowGroup][0] + direction + k->imageOffset;
}

void WalkerArrowActionLive(const ArrowLive *c)
{
    ArrowAction(c, &PlayerArrow);
}

void WalkerEnemyArrowActionLive(const ArrowLive *c)
{
    ArrowAction(c, &EnemyArrow);
}

enum {    
    JavelinSound = 0x18, MaxStrength = 100,
    JavelinGroup = 39, JavelinShadowGroup = 40,           /* 0x00F55CEC, 0x00F55CF4 */
    EnemyJavelinGroup = 621, EnemyJavelinShadowGroup = 620 /* 0x00F56F1C, 0x00F56F14 */ };

static int32_t HasHitPoints(int32_t type)
{
    return type == EnemyWarship || type == EnemyTransport || type == EgyptianWarship || type == EgyptianTransport;
}

static void JavelinHit(const JavelinLive *c, int32_t target,
    const WalkerQueryRecord *shooter, int32_t shooterFormation)
{
    WalkerQueryRecord *t = &c->walkers[target];
    const int32_t targetFormation = t->formationIndex;
    const int32_t type = t->type;
    const int32_t attacker = shooter->type == Ballista ? Ballista
        : shooter->type == Warship ? Warship : c->formations[shooterFormation].strengthClass;
    const int32_t maxDamage = HasHitPoints(type) ? t->maximumHitPoints : WalkerTypeStatsRow(c->walkerTypeStats, type)->maximumDamage;
    const int32_t attack = WalkerTypeStatsRow(c->walkerTypeStats, attacker)->missileAttack;
    int32_t defense = WalkerTypeStatsRow(c->walkerTypeStats, type)->missileDefense, damage = 0;

    if (defense >= MaxDefense) defense = MaxDefense;
    if (attack > 0) {
        damage = (MaxDefense - defense) * attack / 20;
        if (damage < 0) damage = 0;
    }
    if (HasHitPoints(type)) {
        const int32_t left = t->hitPoints - damage;
        if (left > 0) {
            t->hitPoints = left;
        } else {
            t->hitPoints = 0;
            t->actionState = WalkerActionDying;
            t->waitTicks = 0;
            c->die(c->userData, target);
            c->contactLoss(c->userData, targetFormation);
        }
    } else {
        const int32_t total = t->damage + damage;
        if (total > maxDamage) {
            t->damage = (uint8_t)(maxDamage + 1);
            t->actionState = WalkerActionDying;
            t->waitTicks = 0;
            c->die(c->userData, target);
            c->contactLoss(c->userData, targetFormation);
            if (!c->isDangerousAnimal(c->userData, t->type) && !c->isHerdAnimal(c->userData, t->type) &&
                t->type != Criminal && shooter->owner == (uint32_t)*c->currentPlayer) {
                NativeLegionRecord *f = &c->formations[shooterFormation];
                const int32_t strength = f->strength + 1;
                f->strength = (int16_t)(strength >= MaxStrength ? MaxStrength : strength);
            }
        } else {
            t->damage = (uint8_t)total;
        }
    }
    if (targetFormation) {
        c->formations[targetFormation].missileAttackTimeout = 6;
        c->formations[targetFormation].missileAttackFormationId = (int16_t)shooterFormation;
    }
    c->playSound(c->userData, JavelinSound);
}

void WalkerJavelinActionLive(const JavelinLive *c)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const WalkerQueryRecord *shooter;
    int32_t hit, target, shooterFormation, direction;

    w->useCrossCountry = 1;
    if ((int8_t)++w->progressOnTile > ArrowMaxTicks) w->state = WalkerStateDead;
    hit = c->moveCrossCountry(c->userData, id, 4);
    target = c->findInvader(c->userData, *c->currentWalker);
    w = &c->walkers[*c->currentWalker];
    shooter = &c->walkers[w->ownerWalkerId];
    shooterFormation = shooter->formationIndex;
    if (target) {
        if (!(shooter->type == Warship && shooter->state == WalkerStateDead))
            JavelinHit(c, target, shooter, shooterFormation);
        w = &c->walkers[*c->currentWalker];
        w->state = WalkerStateDead;
    } else if (hit) {
        w->state = WalkerStateDead;
    }
    direction = (int8_t)w->direction - *c->orientation * 4;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 32;
        *c->imageDirection = direction;
    }
    if (shooter->type == Sentry || shooter->type == Ballista) {
        w->imageId = c->imageGroups[EnemyJavelinGroup][0] + direction;
        w->cartImageId = c->imageGroups[EnemyJavelinShadowGroup][0] + direction;
    } else {
        w->imageId = c->imageGroups[JavelinGroup][0] + direction;
        w->cartImageId = c->imageGroups[JavelinShadowGroup][0] + direction;
    }
}

enum {  BallistaIdle = 8, BallistaFiring = 9, JavelinKind = 60,
    BallistaSound = 13, BallistaGroup = 594, BallistaFiringGroup = 596 /* 0x00F56E44, 0x00F56E54 */ };

void WalkerBallistaActionLive(const BallistaLive *c)
{
    WalkerQueryRecord *w = &c->walkers[*c->currentWalker];
    const BuildingTypeRecord *b = &c->buildings[w->buildingId];
    const WalkerTypeProperties *stats;
    int32_t firing = 0, direction;

    w->terrainUsage = TerrainUsageWalls;
    w->useCrossCountry = 0;
    w->isGhost = 1;
    w->heightAdjustedTicks = 10;
    w->currentHeight = 45;
    if (b->state != BuildingStateInUse || b->walkerId4 != *c->currentWalker) w->state = WalkerStateDead;
    if (b->numWorkers <= 0) w->state = WalkerStateDead;
    if (b->walkerId <= 0) w->state = WalkerStateDead;
    c->detachFromTile(c->userData, *c->currentWalker);
    w = &c->walkers[*c->currentWalker];
    switch (*c->orientation) {
    case OrientationTop: w->x = b->x; w->y = b->y; break;
    case OrientationRight: w->x = (int16_t)(b->x + 1); w->y = b->y; break;
    case OrientationBottom: w->x = (int16_t)(b->x + 1); w->y = (int16_t)(b->y + 1); break;
    case OrientationLeft: w->x = b->x; w->y = (int16_t)(b->y + 1); break;
    default: break;
    }
    w->gridOffset = *c->gridOrigin + w->x + w->y * 228;
    c->attachToTile(c->userData, *c->currentWalker);
    w = &c->walkers[*c->currentWalker];
    stats = WalkerTypeStatsRow(c->walkerTypeStats, w->type);
    if (w->actionState == WalkerActionDying) {
        w->state = WalkerStateDead;
    } else if (w->actionState == BallistaIdle) {
        if (++w->waitTicks > 20) {
            w->waitTicks = 0;
            if (c->findTarget(c->userData, *c->currentWalker, stats->missileRange)) {
                w = &c->walkers[*c->currentWalker];
                w->actionState = BallistaFiring;
                w->attackTimer = (uint8_t)stats->missileDelay;
            }
        }
    } else if (w->actionState == BallistaFiring) {
        if (++w->attackTimer > stats->missileDelay) {
            firing = 1;
            if (c->findTarget(c->userData, *c->currentWalker, stats->missileRange)) {
                w = &c->walkers[*c->currentWalker];
                ++w->waitTicks;
                w->direction = (uint8_t)c->targetDirection(c->userData, w->x, w->y,
                    *c->resultX, *c->resultY);
                if (w->waitTicks == 10) {
                    c->createProjectile(c->userData, *c->currentWalker, w->x, w->y,
                        *c->resultX, *c->resultY, JavelinKind);
                    c->playSound(c->userData, BallistaSound);
                } else if (w->waitTicks >= 24) {
                    w->waitTicks = 0;
                    w->attackTimer = 0;
                }
            } else {
                c->walkers[*c->currentWalker].actionState = BallistaIdle;
            }
        }
    } else {
        w->actionState = BallistaIdle;
    }
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == BallistaFiring && firing)
        w->imageId = c->imageGroups[BallistaFiringGroup][0] + w->waitTicks / 2 * 8 + direction;
    else
        w->imageId = c->imageGroups[BallistaGroup][0] + direction;
}
