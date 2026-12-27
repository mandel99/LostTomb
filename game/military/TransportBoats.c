#include "military/TransportBoats.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerRecord.h"
#include "military/FormationRecord.h"
#include "core/OriginalBugFixes.h"

enum {
    ShipDirectionArrived = 8, ShipDirectionReroute = 9, ShipDirectionLost = 10,
     TransportDrownTick = 2,
    FormationMaximumWalkers = 16, CrossCountryScale = 15,
    TransportFaceEnemyWait = 20, NearestEnemyKind = 5
};

/* Complete C translation of Pharaoh.exe 0x0040B5E0. */
__declspec(noinline) int32_t FormationLegionIsOnShip(
    const int16_t formationWalkers[16],
    const WalkerRecord *walkers)
{
    int32_t index;
    for (index = 0; index < 16; ++index) {
        const int32_t walkerId = formationWalkers[index];
        if (walkerId == 0) return 0;
        if (walkers[walkerId].actionState == SoldierActionOnShip) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004A43F0. */
__declspec(noinline) int32_t TransportLegionReady(const TransportContext *c,
    int32_t walkerId)
{
    const int32_t formationId = c->walkers[walkerId].shipFormationId;
    const FormationRecord *legion;
    int32_t count, ready = 0;
    if (formationId <= 0)
        return 0;
    legion = &c->formations[formationId];
    count = legion->memberCount;
    for (int32_t i = 0; i < count && legion->memberIds[i] != 0; ++i) {
        const WalkerRecord *soldier = &c->walkers[legion->memberIds[i]];
        if (soldier->actionState != WalkerActionDying && soldier->direction == ShipDirectionArrived)
            ++ready;
    }
    return ready == count ? formationId : 0;
}

/* Complete C translation of Pharaoh.exe 0x004A4470. */
__declspec(noinline) void TransportLegionBoard(const TransportContext *c,
    int32_t formationId)
{
    FormationRecord *legion = &c->formations[formationId];
    legion->isAtFort = 0;
    for (int32_t i = 0; i < FormationMaximumWalkers; ++i) {
        const int32_t id = legion->memberIds[i];
        WalkerRecord *soldier;
        if (id == 0)
            return;
        soldier = &c->walkers[id];
        if (soldier->actionState != WalkerActionDying) {
            soldier->alternativeLocationIndex = 0;
            soldier->actionStateBeforeWait = soldier->actionState;
            soldier->actionState = SoldierActionOnShip;
            c->removeRoute(c->userData, id);
            c->detachFromTile(c->userData, id);
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004A44F0. */
__declspec(noinline) void TransportLegionLand(const TransportContext *c,
    int32_t formationId, int32_t x, int32_t y)
{
    const FormationRecord *legion = &c->formations[formationId];
    for (int32_t i = 0; i < FormationMaximumWalkers; ++i) {
        const int32_t id = legion->memberIds[i];
        WalkerRecord *soldier;
        if (id == 0)
            return;
        soldier = &c->walkers[id];
        if (soldier->actionState != WalkerActionDying) {
            /* Fix of an original game bug: the original linked the soldier
             * on the landing tile without taking him off his old one. A
             * soldier still linked there made the walker lists of two tiles
             * form a ring, and the game froze at the landing. */
            if (OriginalBugFixes)
                c->detachFromTile(c->userData, id);
            soldier->gridOffset = *c->gridOrigin + y * ShipGridStride + x;
            soldier->previousX = soldier->x = (int16_t)x;
            soldier->previousY = soldier->y = (int16_t)y;
            soldier->actionState = soldier->actionStateBeforeWait;
            soldier->crossCountryX = (int16_t)(soldier->x * CrossCountryScale);
            soldier->crossCountryY = (int16_t)(soldier->y * CrossCountryScale);
            c->attachToTile(c->userData, id);
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004A46F0. */
void TransportSink(const TransportContext *c, int32_t walkerId)
{
    const WalkerRecord *ship;
    c->waitTick(c->userData, walkerId);
    ship = &c->walkers[walkerId];
    if (ship->waitTicks != TransportDrownTick)
        return;
    if (ship->hasLegionAboard) {
        FormationRecord *legion = &c->formations[ship->shipFormationId];
        legion->shipWalkerId = 0;
        for (int32_t i = 0; i < FormationMaximumWalkers && legion->memberIds[i] != 0; ++i)
            c->walkers[legion->memberIds[i]].state = WalkerStateDead;
    }
    c->calculateFigures(c->userData);
}

static void Sail(const TransportContext *c, int32_t walkerId)
{
    c->moveTicks(c->userData, walkerId, c->properties[c->walkers[walkerId].type].speed);
}

/* Complete C translation of Pharaoh.exe 0x004A4C40. */
void TransportSailToDock(const TransportContext *c, int32_t walkerId,
    int32_t *moving)
{
    WalkerRecord *ship = &c->walkers[walkerId];
    Sail(c, walkerId);
    if (ship->direction == ShipDirectionArrived) {
        ship->waitTicks = 0;
        *moving = 0;
        if (c->dockOrderRank(c->userData, ship->destinationBuildingId) >= 1 &&
            c->findBestDock(c->userData, walkerId) != ship->destinationBuildingId) {
            c->assignDock(c->userData, walkerId);
            return;
        }
        c->enqueueForBuilding(c->userData, walkerId, ship->destinationBuildingId);
        ship->actionState = TransportShipActionDocked;
    } else if (ship->direction == ShipDirectionReroute || ship->direction == ShipDirectionLost) {
        c->removeRoute(c->userData, walkerId);
    }
}

/* Complete C translation of Pharaoh.exe 0x004A4D00. */
void TransportSailToLegion(const TransportContext *c, int32_t walkerId,
    int32_t *moving)
{
    WalkerRecord *ship = &c->walkers[walkerId];
    Sail(c, walkerId);
    if (ship->direction == ShipDirectionArrived) {
        int32_t formationId;
        *moving = 0;
        formationId = TransportLegionReady(c, walkerId);
        if (formationId == 0)
            return;
        if (formationId == ship->shipFormationId) {
            FormationRecord *legion = &c->formations[formationId];
            if (legion->shipWalkerId == 0) {
                ship->hasLegionAboard = 1;
                legion->orderX = ship->x;
                legion->orderY = ship->y;
                TransportLegionBoard(c, formationId);
                ship->actionState = TransportShipActionMoving;
                legion->shipWalkerId = walkerId;
                ship->waitTicks = 0;
                return;
            }
            ship->actionState = TransportShipActionSailingToLegion;
            ship->shipFormationId = 0;
        }
        ship->waitTicks = 0;
    } else if (ship->direction == ShipDirectionReroute) {
        c->removeRoute(c->userData, walkerId);
    } else if (ship->direction == ShipDirectionLost) {
        c->removeRoute(c->userData, walkerId);
        ship->actionState = TransportShipActionEvading;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A4E10. The landing point starts
   as the native's reused slots (walker id, uninitialised local). */
void TransportSailToLanding(const TransportContext *c, int32_t walkerId,
    int32_t *moving)
{
    WalkerRecord *ship = &c->walkers[walkerId];
    int32_t formationId;
    Sail(c, walkerId);
    formationId = ship->shipFormationId;
    if (ship->direction == ShipDirectionArrived) {
        FormationRecord *legion;
        int32_t x = walkerId, y = 0;
        *moving = 0;
        if (ship->shipLandingX == 0 && ship->shipLandingY == 0)
            return;
        c->landFarthestOnLine(c->userData, ship->shipLandingX, ship->shipLandingY,
            ship->x, ship->y, &x, &y);
        c->nearestFreeLand(c->userData, &x, &y);
        legion = &c->formations[formationId];
        legion->orderX = (int16_t)x;
        legion->orderY = (int16_t)y;
        legion->x = (int16_t)x;
        legion->y = (int16_t)y;
        legion->shipWalkerId = 0;
        TransportLegionLand(c, formationId, x, y);
        ship->hasLegionAboard = 0;
        ship->shipFormationId = 0;
        c->legionMoveTo(c->userData, ship->shipLandingX, ship->shipLandingY, formationId, 0);
        ship->actionState = TransportShipActionMoving;
        ship->shipLandingX = 0;
        ship->shipLandingY = 0;
    } else if (ship->direction == ShipDirectionReroute) {
        c->removeRoute(c->userData, walkerId);
    } else if (ship->direction == ShipDirectionLost) {
        c->removeRoute(c->userData, walkerId);
        ship->actionState = TransportShipActionEvading;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A4F60. */
void TransportDocked(const TransportContext *c, int32_t walkerId)
{
    WalkerRecord *ship = &c->walkers[walkerId];
    const WalkerRecord *enemy;
    if (++ship->waitTicks < TransportFaceEnemyWait)
        return;
    ship->waitTicks = 0;
    enemy = &c->walkers[c->findNearestEnemy(c->userData, walkerId, NearestEnemyKind)];
    ship->previousDirection = (int8_t)c->targetDirection(c->userData, ship->x, ship->y,
        enemy->x, enemy->y);
}

/* Complete C translation of Pharaoh.exe 0x004AD450. */
void TransportEnemyMove(const TransportContext *c, int32_t walkerId,
    int32_t *moving)
{
    WalkerRecord *ship = &c->walkers[walkerId];
    Sail(c, walkerId);
    if (ship->direction == ShipDirectionReroute)
        c->removeRoute(c->userData, walkerId);
    else if (ship->direction == ShipDirectionLost)
        ship->actionState = WalkerActionDying;
    else if (ship->direction == ShipDirectionArrived)
        *moving = 0;
}
