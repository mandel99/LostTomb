#include "walker/SpearLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "military/FormationIds.h"
#include <stddef.h>
_Static_assert(offsetof(NativeLegionRecord,layoutActive05a)==0x5a && offsetof(NativeLegionRecord,strength)==0x7a &&
    offsetof(NativeLegionRecord,missileAttackTimeout)==0x5e && offsetof(NativeLegionRecord,enemyType)==0x6a &&
    offsetof(WalkerQueryRecord,progressOnTile)==0x39 && offsetof(WalkerQueryRecord,maximumHitPoints)==0x12c &&
    offsetof(WalkerQueryRecord,damage)==0x1d && offsetof(WalkerQueryRecord,owner)==0x0f &&
    offsetof(NativeLegionRecord,direction)==0x6b && offsetof(NativeLegionRecord,movementMode)==0x2a &&
    offsetof(NativeLegionRecord,strengthClass)==4,"spear fields");

enum { SpearMaxTicks = 120, WalkerStateDead = 2, WalkerCorpse = 4, MaxDefense = 20,
    TypeEnemyShip = 0x2b, TypeBoatA = 0x4d, TypeBoatB = 0x4e, TypeBoatC = 0x19, EnemyTypeFour = 4 };

static int32_t SpearIsBoat(int32_t type) { return type == TypeBoatB || type == TypeBoatA || type == TypeBoatC; }
static const WalkerTypeProperties *TypeStats(const SpearLive *c, int32_t type)
{
    return WalkerTypeStatsRow(c->walkerTypeStats, type);
}

static void SpearHit(const SpearLive *c, WalkerQueryRecord *w, int32_t target, int32_t shooter, int32_t shooterFormation)
{
    WalkerQueryRecord *t = &c->walkers[target];
    int32_t targetFormation = t->formationId60, type = t->type, bonus = 0, maxDamage = 0, defense, attacker, attack, damage;
    int32_t fromStats = 1; /* the native slot is always written before use */
    NativeLegionRecord *f;
    if (t->owner == (uint32_t)*c->currentPlayer) {
        if (type >= 11 && type <= 13) {
            bonus = (c->formations[targetFormation].strength + 10) / 20;
        } else if (type == Warship) {
            maxDamage = t->maximumHitPoints;
            if (t->actionState == WarshipActionHoldingPosition) bonus = 2;
            fromStats = 0;
        } else if (type == Transport) {
            maxDamage = t->maximumHitPoints;
            fromStats = 0;
        }
    }
    if (fromStats) maxDamage = TypeStats(c, type)->maximumDamage;
    defense = bonus + TypeStats(c, type)->missileDefense;
    if (defense >= MaxDefense) defense = MaxDefense;
    if (SpearIsBoat(t->type)) {
        if (c->walkers[shooter].state == WalkerStateDead) return;
        attacker = c->walkers[shooter].type;
    } else {
        attacker = w->type;
    }
    attack = TypeStats(c, attacker)->missileAttack;
    f = &c->formations[targetFormation];
    if (f->layoutActive05a && f->strengthClass >= 11) {
        if (f->strengthClass <= 12) {
            if (!c->facingAway(c->userData, (int8_t)t->reserved013, f->direction)) defense -= 4;
            else if (f->movementMode >= FormationLayoutLooseLine && f->movementMode <= FormationLayoutLooseLineTurned) defense += 4;
            else if (f->movementMode == FormationLayoutMopUp) defense -= 2;
        } else if (f->strengthClass == Charioteer) {
            if (!c->facingAway(c->userData, (int8_t)t->reserved013, f->direction)) defense -= 4;
            else if (f->movementMode == FormationLayoutMopUp) defense -= 2;
        }
    }
    if (defense < 0) defense = 0;
    if (defense > MaxDefense) defense = MaxDefense;
    damage = 0;
    if (attack) {
        damage = (30 - defense) / 20 * attack;
        if (damage < 0) damage = 0;
    }
    if (SpearIsBoat(t->type)) {
        int32_t left = t->hitPoints - damage;
        if (left > 0) {
            t->hitPoints = left;
        } else {
            t->hitPoints = 0;
            t->actionState = WalkerCorpse;
            t->waitTicks = 0;
            c->die(c->userData, target);
        }
    } else {
        int32_t total = t->damage + damage;
        if (total > maxDamage) {
            t->damage = (uint8_t)(maxDamage + 1);
            t->actionState = WalkerCorpse;
            t->waitTicks = 0;
            c->die(c->userData, target);
            c->killed(c->userData, target);
        } else {
            t->damage = (uint8_t)total;
        }
        f->missileAttackTimeout = 6;
        f->missileAttackFormationId = (int16_t)shooterFormation;
    }
    c->playSound(c->userData, 0x18);
}

void WalkerSpearActionLive(const SpearLive *c)
{
    int32_t id = *c->currentWalker, hit, target, shooter, shooterFormation, direction;
    WalkerQueryRecord *w = &c->walkers[id];
    w->useCrossCountry = 1;
    if (++w->progressOnTile > SpearMaxTicks) w->state = WalkerStateDead;
    hit = c->moveCrossCountry(c->userData, id, 4);
    target = c->hitTarget(c->userData, *c->currentWalker);
    w = &c->walkers[*c->currentWalker];
    shooter = w->ownerWalkerId;
    shooterFormation = c->walkers[shooter].formationId60;
    if (target) {
        SpearHit(c, w, target, shooter, shooterFormation);
        w = &c->walkers[*c->currentWalker];
        w->state = WalkerStateDead;
    } else if (hit) {
        w->state = WalkerStateDead;
    }
    direction = (int8_t)w->direction - *c->orientation * 4;
    *c->imageDirection = direction;
    if (direction < 0) { direction += 32; *c->imageDirection = direction; }
    if (w->type == TypeEnemyShip && c->formations[shooterFormation].enemyType == EnemyTypeFour) {
        w->imageId = *c->enemySpearImage + direction;
        w->cartImageId = *c->enemySpearShadow + direction;
    } else {
        w->imageId = *c->spearImage + direction;
        w->cartImageId = *c->spearShadow + direction;
    }
}
