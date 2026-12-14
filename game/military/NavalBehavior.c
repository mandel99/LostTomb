#include "military/NavalBehavior.h"
#include "scenario/PlayerRecord.h"
#include "walker/WalkerActionIds.h"
#include "military/FormationIds.h"
#include "map/OrientationIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerRecord.h"
#include "military/FormationRecord.h"

enum {
    /* Walker direction results of a move. */
    ShipDirectionCount = 8, ShipDirectionArrived = 8, ShipDirectionReroute = 9, ShipDirectionLost = 10,
    /* Secondary actions (walker +0x15C). */
    ShipModeTransportSailing = 9, ShipModeFollowing = 9, ShipModeWarshipSailing = 11,
    ShipModeWaiting = 16, ShipModePatrol = 22,
    ShipMoveModeAnchored = 2,
    RamCooldownTicks = 15, DockedRamReduction = 20,
    EvadeTicks = 75, EvadeRange = 18, DamagedPercent = 15,
    TransportEvadeWait = 100, LandingBlockedWait = 50,
    PatrolBaseTicks = 75, PatrolRandomTicks = 30,
    TargetRecheckTicks = 10, MissileFiredWrap = 100, WarshipMissileKind = 60,
    AnimationFrames = 12, SinkingFrames = 0x21, SinkingImageLast = 0x16,
    MonthsPerYear = 12, WarshipStayMonths = 4,
    InvasionSequenceMaximum = 32000,
    InvasionFormationSoldiers = 16, InvasionSoldierWaitSlots = 20, InvasionSoldierWaitStep = 10,
    TerrainTreeRockElevation = 0x203, TerrainWater = 0x04, TerrainRoad = 0x40,
    TerrainBuildingCanalWallGatehouse = 0xC108
};

/* Invader walker types by formation group (0x004AD4C0). */
static const uint8_t foreignInvaderTypes[3] = { EnemyInfantry, EnemyArcher, EnemyChariot };
static const uint8_t egyptianInvaderTypes[3] = { EgyptianInfantry, EgyptianArcher, EgyptianChariot };
enum { BedouinInvaderType = 99 };

/* Probe steps of the three escape lines away from each threat direction
   (dx0, dy0, dx1, dy1, dx2, dy2), shared by the three evade states. */
static const int8_t escapeSteps[ShipDirectionCount][6] = {
    { 0, -10, 10, -10, -10, -10 }, { 0, -10, 10, -10, 10, 0 },
    { 10, -10, 10, 0, 10, 10 }, { 10, 0, 10, 10, 0, 10 },
    { 10, 10, 0, 10, -10, 10 }, { 0, 10, -10, 0, -10, 10 },
    { -10, 0, -10, 10, -10, -10 }, { -10, 0, -10, -10, 0, -10 }
};

static int32_t ClampDirection(int32_t direction)
{
    if (direction >= 7) return 7;
    return direction < 0 ? 0 : direction;
}

static int32_t StepRamCooldown(int32_t cooldown)
{
    cooldown -= 1;
    if (cooldown < 0) return 0;
    return cooldown >= RamCooldownTicks ? RamCooldownTicks : cooldown;
}

static int32_t Facing(const WalkerRecord *w)
{
    const int8_t direction = (int8_t)w->direction;
    return direction >= ShipDirectionCount ? (int8_t)w->previousDirection : direction;
}

/* Shared ram of 0x004A6160 and 0x004AE2C0. */
static void RamTarget(const NavalContext *c, int32_t id, int32_t target, int32_t reduction)
{
    WalkerRecord *s = &c->walkers[id], *t = &c->walkers[target];
    const int32_t divisor = c->ramDivisors[Facing(t) * 8 + (int8_t)s->direction];
    int32_t damage = s->marchTilesMoved >= c->properties[s->type].fastRunTileLimit ?
        s->combatAttack : s->combatAttackBonus;
    int32_t turn, shipDirection, targetDirection;
    damage = (damage - reduction) / divisor;
    c->playRamSound(c->userData, divisor);
    t->hitPoints -= damage;
    c->removeRoute(c->userData, id);
    turn = (*c->randomValue & 2) - 1;
    shipDirection = ClampDirection((int8_t)s->direction + turn);
    targetDirection = ClampDirection((int8_t)t->direction - turn);
    s->direction = (int8_t)shipDirection;
    t->direction = (int8_t)targetDirection;
    s->ramCooldownTicks = RamCooldownTicks;
    s->actionState = InvaderWarshipActionAttacking;
    s->targetWalkerId = 0;
    c->spawnDust(c->userData, t->x, t->y, 0, 0);
}

static int32_t InvasionFormations(int32_t count, int32_t sizes[4])
{
    if (count <= 0) return 0;
    if (count <= InvasionFormationSoldiers) { sizes[0] = count; return 1; }
    if (count <= 2 * InvasionFormationSoldiers) { sizes[1] = count / 2; sizes[0] = count - sizes[1]; return 2; }
    sizes[1] = sizes[2] = count / 3; sizes[0] = count - 2 * sizes[1]; return 3;
}

/* Complete C translation of Pharaoh.exe 0x004AD4C0. */
__declspec(noinline) void EnemyTransportUnload(const NavalContext *c,
    int32_t walkerId, int32_t x, int32_t y)
{
    WalkerRecord *s = &c->walkers[walkerId];
    const int32_t nation = s->invasionNation, soldiers = s->invasionSoldiers;
    const int32_t param = s->invasionFormationParam, eventId = s->invasionEventId;
    int32_t types[3], percent[3], counts[3], formations[3], sizes[3][4] = { { 0 } };
    int32_t layout = FormationLayoutEnemyDoubleLine, created = 0;
    int16_t sequence = (int16_t)(*c->invasionSequence + 1);
    *c->invasionSequence = sequence > InvasionSequenceMaximum ? 1 : sequence;
    for (int32_t group = 0; group < 3; ++group) {
        types[group] = nation == InvasionNationEgyptian ? egyptianInvaderTypes[group] :
            nation == InvasionNationBedouin ? BedouinInvaderType : foreignInvaderTypes[group];
        percent[group] = nation == InvasionNationBedouin && group > 0 ? 0 :
            c->properties[types[group]].invasionPercentage;
    }
    if (nation == InvasionNationBedouin) layout = FormationLayoutMob;
    (void)c->adjustByPercentage(c->userData, soldiers, percent[0]);
    counts[1] = c->adjustByPercentage(c->userData, soldiers, percent[1]);
    counts[2] = c->adjustByPercentage(c->userData, soldiers, percent[2]);
    counts[0] = soldiers - counts[2] - counts[1];
    for (int32_t group = 0; group < 3; ++group)
        formations[group] = InvasionFormations(counts[group], sizes[group]);
    for (int32_t group = 0; group < 3; ++group) {
        for (int32_t k = 0; k < formations[group]; ++k) {
            const int32_t formationId = c->allocateFormation(c->userData, types[group], layout, WalkerDirectionTop, x, y);
            FormationRecord *f;
            int32_t soldier = 0;
            if (formationId <= 0)
                continue;
            f = &c->formations[formationId];
            f->attackType = (int16_t)param;
            f->orientation = OrientationTop;
            f->enemyType = (uint8_t)nation;
            f->invasionEventId = (int16_t)eventId;
            f->invasionSequence = *c->invasionSequence;
            for (; soldier < sizes[group][k]; ++soldier) {
                const int32_t id = c->createWalker(c->userData, 0, types[group], x, y, WalkerDirectionTop);
                WalkerRecord *w = &c->walkers[id];
                w->isFriendly = 0;
                w->actionState = EnemyActionRegrouping;
                w->waitTicks = (int16_t)((soldier + created * InvasionSoldierWaitSlots + 1) * InvasionSoldierWaitStep);
                w->formationIndex = (int16_t)formationId;
                c->nameWalker(c->userData, id);
                w->isGhost = 1;
            }
            ++created;
            s->waitTicks = (int16_t)((soldier + created * InvasionSoldierWaitSlots + 1) * InvasionSoldierWaitStep);
        }
    }
    s->hasLegionAboard = 0;
    s->actionState = InvaderTransportActionWaiting;
}

/* Complete C translation of Pharaoh.exe 0x004ADB40. */
__declspec(noinline) void EnemyTransportGoToLanding(const NavalContext *c,
    int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s = &c->walkers[walkerId];
    c->moveTicks(c->userData, walkerId, c->properties[s->type].speed);
    if (s->direction == ShipDirectionArrived) {
        int32_t x = s->shipLandingX, y = s->shipLandingY, grid;
        uint32_t terrain;
        *moving = 0;
        c->nearestFreeLand(c->userData, &x, &y);
        grid = *c->gridOrigin + y * ShipGridStride + x;
        terrain = c->terrain[grid];
        if (terrain & TerrainTreeRockElevation) {
            s->waitTicks = LandingBlockedWait; s->hasLegionAboard = 0; s->actionState = InvaderTransportActionWaiting;
        }
        if (terrain & TerrainWater) {
            if (!(terrain & TerrainRoad)) {
                s->waitTicks = LandingBlockedWait; s->hasLegionAboard = 0; s->actionState = InvaderTransportActionWaiting;
            }
        } else if (terrain & TerrainBuildingCanalWallGatehouse) {
            c->collapseCell(c->userData, x, y, grid);
        }
        EnemyTransportUnload(c, walkerId, x, y);
        c->invasionWarning(c->userData, s->invasionEventId, s->gridOffset);
    } else if (s->direction == ShipDirectionReroute) {
        c->removeRoute(c->userData, walkerId);
    } else if (s->direction == ShipDirectionLost) {
        s->actionState = WalkerActionDying;
    }
}

/* Complete C translation of Pharaoh.exe 0x004ADC80. */
__declspec(noinline) void EnemyTransportGoAway(const NavalContext *c, int32_t walkerId)
{
    WalkerRecord *s = &c->walkers[walkerId];
    c->moveTicks(c->userData, walkerId, c->properties[s->type].speed);
    if (s->direction == ShipDirectionReroute) {
        c->removeRoute(c->userData, walkerId);
        return;
    }
    if (s->direction == ShipDirectionLost) {
        s->actionState = WalkerActionDying;
        return;
    }
    if (s->direction != ShipDirectionArrived)
        return;
    if (s->x == c->riverEntry[0] && s->y == c->riverEntry[1]) {
        s->destinationX = c->riverExit[0];
        s->destinationY = c->riverExit[1];
        s->actionState = InvaderTransportActionLeaving;
        c->removeRoute(c->userData, walkerId);
    } else if (s->x == c->riverExit[0] && s->y == c->riverExit[1]) {
        if (!s->hasLegionAboard) {
            s->actionState = WalkerActionDying;
            return;
        }
        c->removeRoute(c->userData, walkerId);
        s->actionState = InvaderTransportActionWaiting;
    } else {
        s->destinationX = c->riverEntry[0];
        s->destinationY = c->riverEntry[1];
        s->actionState = InvaderTransportActionLeaving;
        c->removeRoute(c->userData, walkerId);
    }
}

/* Escape from the closest ship: shared tail of the three evade states. */
static int32_t Escape(const NavalContext *c, int32_t walkerId, int32_t any)
{
    WalkerRecord *s = &c->walkers[walkerId];
    const int32_t enemy = c->findClosestShip(c->userData, walkerId, EvadeRange, any);
    const WalkerRecord *e;
    const int8_t *step;
    int32_t x = 0, y = 0, direction;
    if (enemy == 0)
        return 0;
    e = &c->walkers[enemy];
    direction = c->generalDirection(c->userData, e->x, e->y, s->x, s->y);
    step = escapeSteps[direction > 6 ? 7 : direction];
    c->pickEscape(c->userData, &x, &y, step[0], step[1], step[2], step[3], step[4], step[5], walkerId);
    s->destinationX = (int16_t)x;
    s->destinationY = (int16_t)y;
    c->removeRoute(c->userData, walkerId);
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004ADD90. */
__declspec(noinline) void EnemyTransportEvade(const NavalContext *c,
    int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s = &c->walkers[walkerId];
    if (s->shipOrder == ShipModeTransportSailing) {
        c->transportMove(c->userData, walkerId, moving);
        if (s->direction == ShipDirectionArrived) {
            s->shipOrder = ShipModeWaiting;
            *moving = 0;
        }
        return;
    }
    if (s->shipOrder != ShipModeWaiting)
        return;
    *moving = 0;
    if (++s->waitTicks < EvadeTicks)
        return;
    s->waitTicks = 0;
    if (Escape(c, walkerId, 1))
        s->shipOrder = ShipModeTransportSailing;
}

/* Image of a ship after its action (tail of the four action dispatchers). */
static void SetShipImage(const NavalContext *c, int32_t moving, int32_t storeDirection,
    int32_t checkAnchor, const int32_t *movingImage, const int32_t *corpseImage,
    const int32_t *idleImage)
{
    WalkerRecord *s = &c->walkers[*c->currentWalkerId];
    int32_t direction = Facing(s) - *c->viewOrientation;
    if (direction < 0) direction += 8;
    if (storeDirection) *c->imageDirection = direction;
    if (s->actionState == WalkerActionDying) {
        if (s->waitTicks < SinkingFrames) {
            s->imageId = *corpseImage + s->waitTicks / 3 + direction / 8;
        } else {
            int32_t frame = s->waitTicks - SinkingFrames;
            if (frame >= SinkingImageLast + 1) frame = SinkingImageLast;
            s->imageId = *c->sinkingImage + frame;
        }
    } else if (moving && (!checkAnchor || s->movementPhase != ShipMoveModeAnchored)) {
        s->imageId = *movingImage + (s->animationFrame / 3) * 8 + direction;
    } else {
        s->imageId = *idleImage + direction;
    }
}

/* Common start of the four action dispatchers: returns the walker id. */
static int32_t StartShipAction(const NavalContext *c, int32_t enemy, int32_t evading)
{
    int32_t id = *c->currentWalkerId, percent;
    WalkerRecord *s;
    if (enemy) {
        int32_t *ticks = (int32_t *)((uint8_t *)c->enemyShipTicks +
            *c->currentPlayer * sizeof(CityRecord));
        ++*ticks;
    }
    s = &c->walkers[id];
    if (enemy) s->isBoat = 1;
    if (++s->animationFrame >= AnimationFrames) s->animationFrame = 0;
    if (s->hitPoints <= 0) s->actionState = WalkerActionDying;
    percent = c->percentOf(c->userData, s->hitPoints, s->maximumHitPoints);
    if (percent <= DamagedPercent && percent > 0) {
        s = &c->walkers[*c->currentWalkerId];
        s->actionState = (uint8_t)evading;
        s->shipOrder = ShipModeWaiting;
        if (evading == InvaderTransportActionEvading) s->waitTicks = TransportEvadeWait;
    }
    return *c->currentWalkerId;
}

static void TransportAction(const NavalContext *c, int32_t enemy)
{
    int32_t moving = 1, id;
    WalkerRecord *s;
    StartShipAction(c, enemy, InvaderTransportActionEvading);
    c->rerouteTick(c->userData);
    id = *c->currentWalkerId;
    s = &c->walkers[id];
    switch (s->actionState) {
    case WalkerActionDying: c->sink(c->userData, id); break;
    case InvaderTransportActionWaiting: c->transportWait(c->userData, id, &moving); break;
    case InvaderTransportActionMoving: c->transportMove(c->userData, id, &moving); break;
    case InvaderTransportActionEvading: EnemyTransportEvade(c, id, &moving); break;
    case InvaderTransportActionIdle: break; /* the native calls the no-op 0x0051F780 */
    case InvaderTransportActionLanding: EnemyTransportGoToLanding(c, id, &moving); break;
    case InvaderTransportActionLeaving: EnemyTransportGoAway(c, id); break;
    default: s->actionState = InvaderTransportActionLeaving; break;
    }
    if (enemy)
        SetShipImage(c, moving, 1, 0, c->enemyTransportMovingImage,
            c->enemyTransportCorpseImage, c->enemyTransportIdleImage);
    else
        SetShipImage(c, moving, 1, 0, c->egyptianTransportMovingImage,
            c->egyptianTransportCorpseImage, c->egyptianTransportIdleImage);
}

/* Complete C translation of Pharaoh.exe 0x004ADF60. */
void EnemyTransportAction(const NavalContext *c) { TransportAction(c, 1); }
/* Complete C translation of Pharaoh.exe 0x004AFC40. */
void EgyptianTransportAction(const NavalContext *c) { TransportAction(c, 0); }

/* Complete C translation of Pharaoh.exe 0x004AE2C0. */
__declspec(noinline) void EnemyWarshipRam(const NavalContext *c,
    int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s;
    c->moveShip(c->userData, walkerId, 1);
    *moving = 1;
    s = &c->walkers[walkerId];
    if (s->ramCooldownTicks != 0) {
        s->ramCooldownTicks = StepRamCooldown(s->ramCooldownTicks);
    } else {
        const int32_t target = c->enemyFindRamTarget(c->userData, walkerId);
        if (target != 0) {
            const WalkerRecord *t = &c->walkers[target];
            const int32_t reduction = t->type == Warship &&
                t->actionState == WarshipActionHoldingPosition ? DockedRamReduction : 0;
            RamTarget(c, walkerId, target, reduction);
        }
    }
    if (s->direction == ShipDirectionArrived) {
        s->actionState = InvaderWarshipActionAttacking;
        s->shipOrder = ShipModeWaiting;
    } else if (s->direction == ShipDirectionReroute) {
        c->removeRoute(c->userData, walkerId);
    } else if (s->direction == ShipDirectionLost) {
        s->actionState = WalkerActionDying;
        c->removeRoute(c->userData, walkerId);
    }
}

/* Complete C translation of Pharaoh.exe 0x004AE490. */
__declspec(noinline) void EnemyWarshipEvade(const NavalContext *c,
    int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s = &c->walkers[walkerId];
    if (s->shipOrder == ShipModeWarshipSailing) {
        c->warshipMove(c->userData, walkerId, moving);
        if (s->direction == ShipDirectionArrived)
            s->shipOrder = ShipModeWaiting;
        return;
    }
    if (s->shipOrder != ShipModeWaiting || ++s->waitTicks < EvadeTicks)
        return;
    s->waitTicks = 0;
    if (Escape(c, walkerId, 1))
        s->shipOrder = ShipModeWarshipSailing;
    else
        s->actionState = InvaderWarshipActionPatrolling;
}

/* Complete C translation of Pharaoh.exe 0x004AEB00. */
__declspec(noinline) void EnemyWarshipPatrol(const NavalContext *c,
    int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s;
    int32_t limit, tileX = walkerId, tileY = 0;
    uint8_t found;
    c->moveShip(c->userData, walkerId, 0);
    *moving = 1;
    s = &c->walkers[walkerId];
    ++s->waitTicks;
    limit = (int32_t)CrtRandomNext(c->crtRandom) % PatrolRandomTicks + PatrolBaseTicks;
    if (s->waitTicks >= limit) {
        s->waitTicks = 0;
        s->actionState = InvaderWarshipActionAttacking;
        s->shipOrder = ShipModeWaiting;
    }
    if (s->direction == ShipDirectionReroute || s->direction == ShipDirectionLost) {
        c->removeRoute(c->userData, walkerId);
        return;
    }
    if (s->direction != ShipDirectionArrived)
        return;
    found = c->landingWaterTile(c->userData, &tileX, &tileY);
    if (s->x == c->riverEntry[0] && s->y == c->riverEntry[1]) {
        if (found) {
            s->destinationX = (int16_t)tileX;
            s->destinationY = (int16_t)tileY;
        } else {
            s->destinationX = c->riverExit[0];
            s->destinationY = c->riverExit[1];
        }
    } else if (found && s->x == tileX && s->y == tileY) {
        s->destinationX = c->riverExit[0];
        s->destinationY = c->riverExit[1];
    } else {
        s->destinationX = c->riverEntry[0];
        s->destinationY = c->riverEntry[1];
    }
    s->actionState = InvaderWarshipActionPatrolling;
    c->removeRoute(c->userData, walkerId);
}

static void LocalWarshipAction(const NavalContext *c, int32_t enemy)
{
    int32_t moving = 0, id;
    WalkerRecord *s;
    id = StartShipAction(c, enemy, InvaderWarshipActionEvading);
    s = &c->walkers[id];
    if ((s->waitTicksNextTarget + WarshipStayMonths) % MonthsPerYear == *c->gameMonth) {
        s->actionState = InvaderWarshipActionLeaving;
        s->destinationX = c->riverExit[0];
        s->destinationY = c->riverExit[1];
    }
    c->rerouteTick(c->userData);
    id = *c->currentWalkerId;
    s = &c->walkers[id];
    switch (s->actionState) {
    case WalkerActionDying: c->sink(c->userData, id); break;
    case InvaderWarshipActionWaiting:
        c->warshipWait(c->userData, id, &moving);
        if (enemy) c->warshipShoot(c->userData, *c->currentWalkerId);
        break;
    case InvaderWarshipActionRamming:
        EnemyWarshipRam(c, id, &moving);
        if (enemy) c->warshipShoot(c->userData, *c->currentWalkerId);
        break;
    case InvaderWarshipActionAttacking: c->warshipAttack(c->userData, id, &moving); break;
    case InvaderWarshipActionMoving:
        c->warshipMove(c->userData, id, &moving);
        if (enemy) c->warshipShoot(c->userData, *c->currentWalkerId);
        break;
    case InvaderWarshipActionEvading:
        EnemyWarshipEvade(c, id, &moving);
        if (enemy) c->warshipShoot(c->userData, *c->currentWalkerId);
        break;
    case InvaderWarshipActionPatrolling:
        EnemyWarshipPatrol(c, id, &moving);
        if (enemy) c->warshipShoot(c->userData, *c->currentWalkerId);
        break;
    case InvaderWarshipActionLeaving: c->warshipLeave(c->userData, id, &moving); break;
    default: s->actionState = InvaderWarshipActionPatrolling; break;
    }
    if (enemy)
        SetShipImage(c, moving, 0, 1, c->enemyWarshipMovingImage,
            c->enemyWarshipCorpseImage, c->enemyWarshipIdleImage);
    else
        SetShipImage(c, moving, 0, 1, c->egyptianWarshipMovingImage,
            c->egyptianWarshipCorpseImage, c->egyptianWarshipIdleImage);
}

/* Complete C translation of Pharaoh.exe 0x004AEE10. */
void EnemyWarshipAction(const NavalContext *c) { LocalWarshipAction(c, 1); }
/* Complete C translation of Pharaoh.exe 0x004AF970. */
void EgyptianWarshipAction(const NavalContext *c) { LocalWarshipAction(c, 0); }

/* Complete C translation of Pharaoh.exe 0x004A6160. */
__declspec(noinline) void WarshipMoveToAttack(const NavalContext *c,
    int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s;
    c->moveShip(c->userData, walkerId, 1);
    s = &c->walkers[walkerId];
    if (s->ramCooldownTicks != 0) {
        s->ramCooldownTicks = StepRamCooldown(s->ramCooldownTicks);
    } else {
        const int32_t target = c->warshipFindRamTarget(c->userData, walkerId);
        if (target != 0)
            RamTarget(c, walkerId, target, 0);
    }
    if (s->direction == ShipDirectionArrived)
        *moving = 0;
    else if (s->direction == ShipDirectionReroute || s->direction == ShipDirectionLost)
        c->removeRoute(c->userData, walkerId);
}

/* Complete C translation of Pharaoh.exe 0x004A6890. */
__declspec(noinline) void WarshipSailToDestination(const NavalContext *c,
    int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s = &c->walkers[walkerId];
    if (s->x == s->destinationX && s->y == s->destinationY) {
        s->direction = ShipDirectionArrived;
    } else {
        c->moveShip(c->userData, walkerId, 0);
        *moving = 1;
    }
    if (s->direction == ShipDirectionReroute || s->direction == ShipDirectionLost) {
        c->removeRoute(c->userData, walkerId);
        return;
    }
    if (s->direction != ShipDirectionArrived)
        return;
    *moving = 0;
    if (s->actionState != WarshipActionHoldingPosition && s->actionState != WarshipActionHunting &&
        s->actionState != WarshipActionReturningToDock && c->shipIsDocked(c->userData, walkerId)) {
        s->actionState = WarshipActionPatrolling;
        s->shipOrder = ShipModePatrol;
        s->savedSourceX = s->x;
        s->savedSourceY = s->y;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A6970. */
void WarshipEvade(const NavalContext *c, int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s = &c->walkers[walkerId];
    if (s->shipOrder == ShipModeWarshipSailing) {
        WarshipSailToDestination(c, walkerId, moving);
        if (s->direction == ShipDirectionArrived) {
            s->shipOrder = ShipModeWaiting;
            *moving = 0;
        }
        return;
    }
    if (s->shipOrder != ShipModeWaiting)
        return;
    *moving = 0;
    if (++s->waitTicks < EvadeTicks)
        return;
    s->waitTicks = 0;
    if (Escape(c, walkerId, 0))
        s->shipOrder = ShipModeWarshipSailing;
}

/* Complete C translation of Pharaoh.exe 0x004A6D40. */
void WarshipAttackShip(const NavalContext *c, int32_t walkerId, int32_t *moving)
{
    WalkerRecord *s = &c->walkers[walkerId], *t;
    int32_t target = s->targetWalkerId;
    if (target == 0 || c->walkers[target].state != WalkerStateAlive ||
        c->walkers[target].actionState == WalkerActionDying) {
        target = c->findEnemy(c->userData, walkerId, ShipGridStride);
        s->targetWalkerId = (int16_t)target;
        s->shipOrder = ShipModeWaiting;
    }
    t = &c->walkers[target];
    if (s->shipOrder == ShipModeFollowing) {
        int32_t dx = s->x > t->x ? s->x - t->x : (s->x < t->x ? t->x - s->x : 0);
        int32_t dy = s->y > t->y ? s->y - t->y : (s->y < t->y ? t->y - s->y : 0);
        const WalkerTypeProperties *p = &c->properties[s->type];
        *c->targetDistanceX = dx;
        *c->targetDistanceY = dy;
        s->attackImageOffset = 0;
        if ((dx >= dy ? dx : dy) < p->missileRange) {
            ++s->attackTimer;
            if (s->attackTimer > p->missileDelay) {
                s->attackTimer = 0;
                if (target != 0) s->attackImageOffset = 1;
            }
        }
        if (s->attackImageOffset != 0) {
            if (s->attackImageOffset == 1)
                c->createProjectile(c->userData, walkerId, s->x, s->y, t->x, t->y, WarshipMissileKind);
            if (++s->attackImageOffset > MissileFiredWrap)
                s->attackImageOffset = 0;
        }
        WarshipMoveToAttack(c, walkerId, moving);
        if (s->direction != ShipDirectionArrived) {
            if (++s->waitTicks <= TargetRecheckTicks)
                return;
            s->waitTicks = 0;
            if (s->destinationX == t->x || s->destinationY == t->y)
                return;
        }
        s->shipOrder = ShipModeWaiting;
        c->removeRoute(c->userData, walkerId);
        return;
    }
    if (s->shipOrder != ShipModeWaiting)
        return;
    if (target != 0) {
        s->shipOrder = ShipModeFollowing;
        s->direction = s->previousDirection;
        s->destinationX = t->x;
        s->destinationY = t->y;
        s->targetWalkerId = (int16_t)target;
        c->removeRoute(c->userData, walkerId);
        return;
    }
    s->actionState = s->actionStateBeforeWait;
    s->destinationX = s->x;
    s->destinationY = s->y;
    s->savedSourceX = s->x;
    s->savedSourceY = s->y;
    if (s->actionState == WarshipActionPatrolling)
        s->shipOrder = ShipModePatrol;
    else if (s->actionState == WarshipActionHunting)
        s->shipOrder = ShipModeWaiting;
    s->targetWalkerId = 0;
    c->removeRoute(c->userData, walkerId);
}
