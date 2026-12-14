#include "military/BoatDockStates.h"
#include "walker/WalkerMotionIds.h"

/* Complete hot-C translation of native 0x004A4950. */
void BoatMoveToDock(BoatDockContext *context,
    int32_t walkerId, int32_t *moving)
{
    WalkerQueryRecord *boat = &context->walkers[walkerId];
    const int32_t buildingId = boat->buildingId;
    if (boat->x == boat->destinationX && boat->y == boat->destinationY)
        boat->direction = WalkerDirectionArrived;
    else
        context->moveTicks(context->userData, walkerId,
            context->properties[boat->type].speed);

    if (boat->direction == WalkerDirectionReroute || boat->direction == WalkerDirectionLost) {
        context->removeRoute(context->userData, walkerId);
    } else if (boat->direction == WalkerDirectionArrived) {
        *moving = 0;
        if (boat->actionState != TransportShipActionHoldingPosition &&
            boat->actionState != TransportShipActionSailingToDock &&
            context->isDocked(context->userData, walkerId)) {
            boat->actionState = TransportShipActionEvading;
            boat->transportOrder15c = 16;
        }
    }
    if (buildingId) {
        BoatDockBuilding *dock = &context->buildings[buildingId];
        context->waterTileNextTo(context->userData, dock->x, dock->y, dock->size);
        dock->dockedBoatId = (int16_t)(*context->mapResultX == boat->x &&
            *context->mapResultY == boat->y ? walkerId : 0);
    }
}

/* Complete hot-C translation of native 0x004A4A80, including all eight
 * escape-offset cases and the wrapping signed WORD wait counter. */
void BoatEvade(BoatDockContext *context,
    int32_t walkerId, int32_t *moving)
{
    static const int32_t escape[8][6] = {
        { 0, -10, 10, -10, -10, -10 },
        { 0, -10, 10, -10, 10, 0 },
        { 10, -10, 10, 0, 10, 10 },
        { 10, 0, 10, 10, 0, 10 },
        { 10, 10, 0, 10, -10, 10 },
        { 0, 10, -10, 0, -10, 10 },
        { -10, 0, -10, 10, -10, -10 },
        { -10, 0, -10, -10, 0, -10 }
    };
    WalkerQueryRecord *boat = &context->walkers[walkerId];
    if (boat->transportOrder15c == 9) {
        BoatMoveToDock(context, walkerId, moving);
        if (boat->direction == WalkerDirectionArrived) {
            boat->transportOrder15c = 16;
            *moving = 0;
        }
        return;
    }
    if (boat->transportOrder15c != 16) return;
    *moving = 0;
    boat->waitTicks = (int16_t)((uint16_t)boat->waitTicks + 1u);
    if (boat->waitTicks < 75) return;
    boat->waitTicks = 0;
    const int32_t enemyId = context->findClosest(context->userData,
        walkerId, 18, 0);
    if (enemyId == 0) return;
    const WalkerQueryRecord *enemy = &context->walkers[enemyId];
    uint32_t direction = (uint8_t)context->generalDirection(
        context->userData, enemy->x, enemy->y, boat->x, boat->y);
    if (direction > 6) direction = WalkerDirectionTopLeft;
    const int32_t *offsets = escape[direction];
    int32_t x, y;
    context->pickEscapePoint(context->userData, &x, &y,
        offsets[0], offsets[1], offsets[2], offsets[3], offsets[4], offsets[5],
        walkerId);
    boat->destinationX = (int16_t)x;
    boat->destinationY = (int16_t)y;
    context->removeRoute(context->userData, walkerId);
    boat->transportOrder15c = 9;
    boat->animationFrame = 0;
}
