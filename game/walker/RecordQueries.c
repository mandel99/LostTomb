#include "walker/RecordQueries.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "building/TypeQueries.h"
#include "building/ModelTypes.h"
#include "core/MemoryFill.h"
#include "map/BuildingAccessQueries.h"
#include "walker/CombatSteps.h"
#include "military/FormationIds.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "map/OrientationIds.h"
#include "walker/TerrainUsageIds.h"

/* 0x00493610 */
void WalkerUpdateServiceRoaming(
    const ServiceRoamingContext *context)
{
    int32_t walkerId = *context->currentWalkerId;
    WalkerQueryRecord *walker = &context->walkers[walkerId];
    const uint8_t action = walker->actionState;
    const int16_t homeBuildingId = walker->buildingId;
    const uint32_t speed = (uint32_t)context->properties[walker->type].speed;

    if (action == WalkerActionFighting) {
        WalkerMeleeTick(context->melee, walkerId);
        return;
    }
    if (action == WalkerActionDying) {
        WalkerWaitTick(context->walkers, walkerId);
        return;
    }
    if (action == ServiceRoamerActionRoaming) {
        walker->isGhost = 0;
        walker->roamLength = (int16_t)((uint16_t)walker->roamLength + 1u);
        if (walker->roamLength >= walker->maxRoamLength) {
            const BuildingTypeRecord *const home =
                &context->buildings[homeBuildingId];
            const uint32_t found = MapRoadExistsWithinDistance(
                context->roadAccess, home->x, home->y, home->size, 2);
            walkerId = *context->currentWalkerId;
            walker = &context->walkers[walkerId];
            if (found == 0) {
                walker->state = WalkerStateDead;
                context->operations->movementUpdate(
                    context->operations->userData, walkerId, 1);
                return;
            }
            walker->actionState = ServiceRoamerActionReturning;
            walker->destinationX = (int16_t)*context->roadAccess->resultX;
            walker->destinationY = (int16_t)*context->roadAccess->resultY;
            WalkerDetachSlotLink(
                context->walkers, context->slotWalkers, walkerId);
            walkerId = *context->currentWalkerId;
            context->walkers[walkerId].roamLength = 0;
        }
        context->operations->movementUpdate(
            context->operations->userData, walkerId, 1);
        return;
    }
    if (action == ServiceRoamerActionReturning) {
        context->operations->moveTicks(
            context->operations->userData, walkerId, speed);
        walker = &context->walkers[*context->currentWalkerId];
        if (walker->direction == WalkerDirectionArrived || walker->direction == WalkerDirectionReroute ||
            walker->direction == WalkerDirectionLost) {
            walker->state = WalkerStateDead;
        }
        return;
    }
    walker->actionState = ServiceRoamerActionRoaming;
    walker->roamLength = walker->maxRoamLength;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004ABD50. Native
 * globals and the 0x00493610 callback are explicit inputs. */
uint32_t WalkerUpdateWaterCarrier(
    WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,
    const int32_t *currentWalkerId,
    int32_t mapViewOrientation,
    int32_t walkingImageBase,
    int32_t corpseImageBase,
    const uint8_t *corpseFrameOffsets,
    int32_t *walkerImageDirection,
    ServiceRoamingUpdate updateServiceRoaming,
    void *userData)
{
    int32_t walkerId = *currentWalkerId;
    WalkerQueryRecord *walker = &walkers[walkerId];
    const BuildingTypeRecord *home;
    int32_t direction;

    walker->terrainUsage = TerrainUsageRoads;
    walker->useCrossCountry = 0;
    walker->maxRoamLength = 0x180;
    home = &buildings[walker->buildingId];
    if (home->state != BuildingStateInUse || home->walkerId != walkerId)
        walker->state = WalkerStateDead;

    ++walker->animationFrame;
    if (walker->animationFrame >= 12)
        walker->animationFrame = 0;

    updateServiceRoaming(userData, 1);
    walkerId = *currentWalkerId;
    walker = &walkers[walkerId];
    direction = (int32_t)(int8_t)walker->direction - mapViewOrientation;
    *walkerImageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *walkerImageDirection = direction;
    }

    if (walker->actionState == WalkerActionDying) {
        const int32_t frame = corpseFrameOffsets[walker->waitTicks / 2];
        walker->imageId = corpseImageBase + frame;
        return (uint32_t)corpseImageBase;
    }
    walker->imageId = walkingImageBase +
        (int32_t)walker->animationFrame * 8 + direction;
    return (uint32_t)direction;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0048E820. Native
 * candidate buffers and routing callback are explicit inputs. */
int32_t ConstableFindClosestEnemy(
    const WalkerQueryRecord *walkers,
    int32_t x, int32_t y, int32_t maxDistance,
    int32_t *candidateCount, int32_t *searchBestDistance,
    int32_t candidateIds[100], int32_t candidateOffsets[100],
    int32_t *distanceX, int32_t *distanceY, /* 0x00D3B4FC/0x00D3B4F8 */
    ConstableFindFirstTarget findFirstTarget,
    void *userData)
{
    int32_t count = 0;

    *candidateCount = 0;
    *searchBestDistance = 10000;
    for (int32_t id = 1; id < WalkerRecordCount; ++id) {
        const WalkerQueryRecord *walker = &walkers[id];
        int32_t multiplier;
        int32_t dx;
        int32_t dy;
        int32_t distance;

        if (walker->state != WalkerStateAlive || walker->targetId084 != 0)
            continue;
        if (count >= 100)
            break;
        if (walker->type == IndigenousNative && walker->actionState == IndigenousNativeActionGoingToAlert) {
            multiplier = 1;
        } else if ((walker->type >= EnemyArcher && walker->type <= KingdomSoldier) ||
                   walker->type == BedouinInfantry) {
            multiplier = 2;
        } else if (walker->type == Crocodile || walker->type == Hyena ||
                   walker->type == Hippo || walker->type == Lion ||
                   walker->type == Scorpion || walker->type == Asp ||
                   walker->type == Mummy) {
            multiplier = 3;
        } else {
            continue;
        }
        dx = x - walker->x;
        if (dx < 0) dx = -dx;
        *distanceX = dx;
        dy = y - walker->y;
        if (dy < 0) dy = -dy;
        *distanceY = dy;
        distance = (dx > dy ? dx : dy) * multiplier;
        if (distance < maxDistance) {
            candidateIds[count] = id;
            candidateOffsets[count] = walker->gridOffset;
            ++count;
        }
    }
    *candidateCount = count;
    if (count != 0) {
        const int32_t index = findFirstTarget(
            userData, x, y, candidateOffsets, count);
        if (index > 0)
            return candidateIds[index - 1];
    }
    return 0;
}

/* Complete two-callee C translation of Pharaoh.exe 0x0048E6F0. */
int32_t ConstableTryEngageEnemy(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t securityBreachDuration,
    int32_t enemyFormationCount,
    int32_t *candidateCount, int32_t *searchBestDistance,
    int32_t candidateIds[100], int32_t candidateOffsets[100],
    int32_t *distanceX, int32_t *distanceY, /* 0x00D3B4FC/0x00D3B4F8 */
    ConstableFindFirstTarget findFirstTarget,
    void *userData)
{
    WalkerQueryRecord *const walker = &walkers[walkerId];
    uint8_t nextTick;
    int32_t enemyId;

    if (securityBreachDuration < 1 && enemyFormationCount < 1)
        return 0;
    switch (walker->actionState) {
    case WalkerActionDying:
    case WalkerActionFighting:
    case LawWalkerActionCreated:
    case LawWalkerActionEnterExit:
    case 12:
    case 13:
    case LawWalkerActionChasing:
    case 15:
        return 0;
    default:
        break;
    }
    nextTick = (uint8_t)(walker->waitTicksNextTarget + 1u);
    walker->waitTicksNextTarget = nextTick;
    if (nextTick < 10) return 0;
    walker->waitTicksNextTarget = 0;
    enemyId = ConstableFindClosestEnemy(
        walkers, walker->x, walker->y, 30,
        candidateCount, searchBestDistance,
        candidateIds, candidateOffsets, distanceX, distanceY,
        findFirstTarget, userData);
    if (enemyId < 1) return 0;
    walker->waitTicksNextTarget = 0;
    walker->actionState = LawWalkerActionChasing;
    walker->destinationX = walkers[enemyId].x;
    walker->destinationY = walkers[enemyId].y;
    walker->targetWalkerId = (int16_t)enemyId;
    walkers[enemyId].targetId084 = (int16_t)walkerId;
    walker->targetWalkerCreatedSequence = walkers[enemyId].createdSequence;
    WalkerDetachSlotLink(walkers, slotWalkers, walkerId);
    return 1;
}

_Static_assert(sizeof(WalkerQueryRecord) == WalkerRecordSize &&
    offsetof(WalkerQueryRecord, animationFrame) == 0x01 &&
    offsetof(WalkerQueryRecord, imageId) == 0x04 &&
    offsetof(WalkerQueryRecord, nextWalkerIdOnSameTile) == 0x08 &&
    offsetof(WalkerQueryRecord, type) == 0x0a &&
    offsetof(WalkerQueryRecord, useCrossCountry) == 0x0c &&
    offsetof(WalkerQueryRecord, state) == 0x0e &&
    offsetof(WalkerQueryRecord, owner) == 0x0f &&
    offsetof(WalkerQueryRecord, x) == 0x14 &&
    offsetof(WalkerQueryRecord, y) == 0x16 &&
    offsetof(WalkerQueryRecord, damage) == 0x1d &&
    offsetof(WalkerQueryRecord, gridOffset) == 0x20 &&
    offsetof(WalkerQueryRecord, destinationGridOffset) == 0x28 &&
    offsetof(WalkerQueryRecord, destinationX) == 0x24 &&
    offsetof(WalkerQueryRecord, destinationY) == 0x26 &&
    offsetof(WalkerQueryRecord, shipLandingX) == 0x30 &&
    offsetof(WalkerQueryRecord, shipLandingY) == 0x32 &&
    offsetof(WalkerQueryRecord, roamLength) == 0x44 &&
    offsetof(WalkerQueryRecord, monumentFromBuilding) == 0x4a &&
    offsetof(WalkerQueryRecord, monumentTravelLength) == 0x54 &&
    offsetof(WalkerQueryRecord, waitTicks) == 0x36 &&
    offsetof(WalkerQueryRecord, actionState) == 0x38 &&
    offsetof(WalkerQueryRecord, countingAction00b) == 0x0b &&
    offsetof(WalkerQueryRecord, slotLinkId) == 0x3a &&
    offsetof(WalkerQueryRecord, routeProgress) == 0x3c &&
    offsetof(WalkerQueryRecord, routeLength) == 0x3e &&
    offsetof(WalkerQueryRecord, maxRoamLength) == 0x42 &&
    offsetof(WalkerQueryRecord, buildingId) == 0x5a &&
    offsetof(WalkerQueryRecord, relatedBuildingId5c) == 0x5c &&
    offsetof(WalkerQueryRecord, entertainmentBuildingId) == 0x5e &&
    offsetof(WalkerQueryRecord, destinationPayload074) == 0x74 &&
    offsetof(WalkerQueryRecord, herdTargetId60) == 0x60 &&
    offsetof(WalkerQueryRecord, isGhost) == 0x65 &&
    offsetof(WalkerQueryRecord, leadingWalkerId) == 0x68 &&
    offsetof(WalkerQueryRecord, nameId) == 0x70 &&
    offsetof(WalkerQueryRecord, terrainUsage) == 0x72 &&
    offsetof(WalkerQueryRecord, dockWaitTicks) == 0x7b &&
    offsetof(WalkerQueryRecord, traderRecordId) == 0x7f &&
    offsetof(WalkerQueryRecord, waitTicksNextTarget) == 0x80 &&
    offsetof(WalkerQueryRecord, targetWalkerId) == 0x82 &&
    offsetof(WalkerQueryRecord, targetId084) == 0x84 &&
    offsetof(WalkerQueryRecord, createdSequence) == 0x86 &&
    offsetof(WalkerQueryRecord, targetWalkerCreatedSequence) == 0x88 &&
    offsetof(WalkerQueryRecord, combatFlag08b) == 0x8b &&
    offsetof(WalkerQueryRecord, combatValue08c) == 0x8c &&
    offsetof(WalkerQueryRecord, combatValue08e) == 0x8e &&
    offsetof(WalkerQueryRecord, combatValue090) == 0x90 &&
    offsetof(WalkerQueryRecord, nameGroup) == 0x98 &&
    offsetof(WalkerQueryRecord, carriedGoods) == 0x9c &&
    offsetof(WalkerQueryRecord, buyerAmounts) == 0xbc &&
    offsetof(WalkerQueryRecord, formationId) == 0x11c &&
    offsetof(WalkerQueryRecord, monumentAction120) == 0x120 &&
    offsetof(WalkerQueryRecord, transportState124) == 0x124 &&
    offsetof(WalkerQueryRecord, hitPoints) == 0x128 &&
    offsetof(WalkerQueryRecord, maximumHitPoints) == 0x12c &&
    offsetof(WalkerQueryRecord, transportState130) == 0x130 &&
    offsetof(WalkerQueryRecord, movementSpeed) == 0x13c &&
    offsetof(WalkerQueryRecord, savedSourceX) == 0x14c &&
    offsetof(WalkerQueryRecord, savedSourceY) == 0x14e &&
    offsetof(WalkerQueryRecord, transportState154) == 0x154,
    "native walker query record layout");
_Static_assert(offsetof(WalkerQueryRecord, cartImageId) == 0x180,
    "native walker cart image field offset");
_Static_assert(sizeof(WalkerMovementRecord) == WalkerRecordSize &&
    offsetof(WalkerMovementRecord, direction) == 9 &&
    offsetof(WalkerMovementRecord, movementTick) == 0x31 &&
    offsetof(WalkerMovementRecord, movementX) == 0x42 &&
    offsetof(WalkerMovementRecord, movementY) == 0x44 &&
    offsetof(WalkerMovementRecord, ghostVisible) == 0x5d &&
    offsetof(WalkerMovementRecord, heightAdjustedTicks) == 0x6f &&
    offsetof(WalkerMovementRecord, heightCurrent) == 0x70 &&
    offsetof(WalkerMovementRecord, heightTarget) == 0x71,
    "native walker movement overlay layout");
_Static_assert(sizeof(WalkerTypeProperties) == 0x38 &&
    offsetof(WalkerTypeProperties, maximumDamage) == 4 &&
    offsetof(WalkerTypeProperties, speed) == 0x20,
    "native walker-properties layout");

/* Complete zero-callee C translation of Pharaoh.exe 0x004B43A0. Native
 * field semantics remain unresolved, so the verified offsets are retained. */
void WalkerStepField4cToward50(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    if (walker->monumentFromPosition < walker->monumentToPosition)
        ++walker->monumentFromPosition;
    else if (walker->monumentFromPosition > walker->monumentToPosition)
        --walker->monumentFromPosition;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B43E0. */
void WalkerStepField4aToward4e(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    if (walker->monumentFromBuilding < walker->monumentToBuilding)
        ++walker->monumentFromBuilding;
    else if (walker->monumentFromBuilding > walker->monumentToBuilding)
        --walker->monumentFromBuilding;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B3F00. */
void WalkerMovementAdvanceTick(
    WalkerMovementRecord walkers[WalkerRecordCount],
    int32_t walkerId)
{
    WalkerMovementRecord *walker = &walkers[walkerId];
    switch ((int8_t)walker->direction) {
        case WalkerDirectionTop:
            walker->movementY = (int16_t)((uint16_t)walker->movementY - 1u);
            break;
        case WalkerDirectionTopRight:
            walker->movementY = (int16_t)((uint16_t)walker->movementY - 1u);
            walker->movementX = (int16_t)((uint16_t)walker->movementX + 1u);
            break;
        case WalkerDirectionRight:
            walker->movementX = (int16_t)((uint16_t)walker->movementX + 1u);
            break;
        case WalkerDirectionBottomRight:
            walker->movementY = (int16_t)((uint16_t)walker->movementY + 1u);
            walker->movementX = (int16_t)((uint16_t)walker->movementX + 1u);
            break;
        case WalkerDirectionBottom:
            walker->movementY = (int16_t)((uint16_t)walker->movementY + 1u);
            break;
        case WalkerDirectionBottomLeft:
            walker->movementY = (int16_t)((uint16_t)walker->movementY + 1u);
            walker->movementX = (int16_t)((uint16_t)walker->movementX - 1u);
            break;
        case WalkerDirectionLeft:
            walker->movementX = (int16_t)((uint16_t)walker->movementX - 1u);
            break;
        case WalkerDirectionTopLeft:
            walker->movementY = (int16_t)((uint16_t)walker->movementY - 1u);
            walker->movementX = (int16_t)((uint16_t)walker->movementX - 1u);
            break;
        default: break;
    }
    if (walker->heightAdjustedTicks != 0u) {
        --walker->heightAdjustedTicks;
        if (walker->heightAdjustedTicks == 0u) {
            walker->ghostVisible = 0;
            return;
        }
        walker->ghostVisible = 1;
        if (walker->heightCurrent < walker->heightTarget)
            ++walker->heightCurrent;
        if (walker->heightCurrent > walker->heightTarget)
            --walker->heightCurrent;
    } else if (walker->heightCurrent != 0u) {
        --walker->heightCurrent;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B28A0. */
void TowerSentryMovementTicks(
    WalkerMovementRecord walkers[WalkerRecordCount],
    int32_t walkerId, int32_t ticks)
{
    WalkerMovementRecord *walker = &walkers[walkerId];
    while (ticks > 0) {
        const uint8_t next = (uint8_t)(walker->movementTick + 1u);
        walker->movementTick = next;
        if ((int8_t)next < 15)
            WalkerMovementAdvanceTick(walkers, walkerId);
        else
            walker->movementTick = 15;
        --ticks;
    }
}
_Static_assert(offsetof(BuildingTypeRecord, dockWalkerIds) == 0xae,
    "native dock walker slots layout");
_Static_assert(sizeof(FormationTotalsRecord) == 0x90 &&
    offsetof(FormationTotalsRecord, kind) == 4 &&
    offsetof(FormationTotalsRecord, memberIds) == 8 &&
    offsetof(FormationTotalsRecord, movementMode) == 0x2a &&
    offsetof(FormationTotalsRecord, anchorX) == 0x2e &&
    offsetof(FormationTotalsRecord, coordinateX36) == 0x36 &&
    offsetof(FormationTotalsRecord, assignmentCursor) == 0x42 &&
    offsetof(FormationTotalsRecord, field5e) == 0x5e &&
    offsetof(FormationTotalsRecord, enemyType) == 0x6a &&
    offsetof(FormationTotalsRecord, direction) == 0x6b &&
    offsetof(FormationTotalsRecord, previousX) == 0x6c &&
    offsetof(FormationTotalsRecord, directionDelay) == 0x70,
    "native formation totals layout");

/* Complete logical-byte C translation of Pharaoh.exe 0x00489970. */
uint8_t WalkerRouteGetFirstAvailable(
    WalkerQueryRecord *walkers, int32_t walkerId,
    int16_t routeOwners[1000], int32_t *routeSlot)
{
    int32_t owner;
    int32_t slot = walkers[walkerId].slotLinkId;
    if (slot != 0) {
        owner = routeOwners[slot];
        if (owner == walkerId) {
            *routeSlot = slot;
            slot = walkers[walkerId].slotLinkId;
            walkers[walkerId].slotLinkId = 0;
            routeOwners[slot] = 0;
            return 1;
        }
        walkers[walkerId].slotLinkId = 0;
    }
    *routeSlot = 1;
    for (;;) {
        slot = *routeSlot;
        owner = routeOwners[slot];
        if (owner == 0) return 1;
        if (owner < 0 || owner >= WalkerRecordCount) {
            routeOwners[*routeSlot] = 0;
            return 1;
        }
        if (walkers[owner].slotLinkId != slot) {
            routeOwners[*routeSlot] = 0;
            return 1;
        }
        if (walkers[owner].state != WalkerStateAlive) {
            walkers[owner].slotLinkId = 0;
            routeOwners[*routeSlot] = 0;
            return 1;
        }
        *routeSlot = slot + 1;
        if (*routeSlot >= 1000) {
            *routeSlot = 0;
            return 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004B77D0. */
void FormationCalculateLegionTotals(
    FormationTotalsRecord formations[50],
    const WalkerQueryRecord *walkers, int32_t *legionCount,
    int32_t *lastLegionId, int32_t *kind13Count)
{
    int32_t formationId;
    *legionCount = 0;
    *lastLegionId = 0;
    *kind13Count = 0;
    for (formationId = 1; formationId < 50; ++formationId) {
        FormationTotalsRecord *formation = &formations[formationId];
        int32_t member;
        if (formation->state != FormationStateInUse || formation->assignmentCursor == 0u)
            continue;
        ++*legionCount;
        *lastLegionId = formationId;
        if (formation->kind == Charioteer) ++*kind13Count;
        if (formation->field5e > 0) continue;
        for (member = 0; member < 16; ++member) {
            const int32_t walkerId = formation->memberIds[member];
            const WalkerQueryRecord *walker;
            if (walkerId == 0) break;
            walker = &walkers[walkerId];
            if (walker->state == WalkerStateAlive && walker->actionState != WalkerActionOnFerry &&
                walker->actionState != WalkerActionWaitingForFerry &&
                walker->actionState != SoldierActionJoiningLegion &&
                walker->actionState != SoldierActionJoiningFromAcademy) {
                formation->anchorX = walker->x;
                formation->anchorY = walker->y;
                break;
            }
        }
    }
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004B6FF0. */
int32_t FormationAllocateGroup(
    FormationTotalsRecord formations[50], uint16_t kind,
    int32_t mode, int32_t orientation, uint16_t x, uint16_t y)
{
    int32_t formationId;
    for (formationId = 10; formationId < 50; ++formationId) {
        FormationTotalsRecord *formation = &formations[formationId];
        if (formation->state != FormationStateUnused) continue;
        if (formation->reservedSlot69 != 0) {
            formation->state = 1;
            continue;
        }
        formation->coordinateX36 = (int16_t)x;
        formation->coordinateY38 = (int16_t)y;
        formation->state = 1;
        formation->assignmentCursor = 0;
        formation->reserved01 = 0;
        formation->kind = (int16_t)kind;
        formation->legionId = (uint8_t)(formationId - 10);
        if (mode == FormationLayoutEnemyDoubleLine)
            mode = (orientation == OrientationTop || orientation == OrientationBottom) ? FormationLayoutTightLine : FormationLayoutTightLineTurned;
        formation->movementMode = (int16_t)mode;
        formation->field2c = 100;
        return formationId;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B8130. */
void FormationUpdateDirections(
    FormationTotalsRecord formations[50],
    const WalkerQueryRecord walkers[WalkerRecordCount])
{
    int32_t formationId;
    /* Formation 0 is never in use; the native starts at formation 1. */
    for (formationId = 1; formationId < 50; ++formationId) {
        FormationTotalsRecord *formation = &formations[formationId];
        int32_t dx, dy;
        if (formation->state != FormationStateInUse || formation->reservedSlot69 != 0)
            continue;
        dx = formation->anchorX < formation->previousX
            ? formation->previousX - formation->anchorX
            : formation->anchorX - formation->previousX;
        dy = formation->anchorY < formation->previousY
            ? formation->previousY - formation->anchorY
            : formation->anchorY - formation->previousY;
        if (formation->directionDelay != 0) {
            --formation->directionDelay;
        } else if (formation->field5c != 0) {
            formation->direction = walkers[formation->memberIds[0]].direction;
        } else {
            const int16_t mode = formation->movementMode;
            if (mode != FormationLayoutMopUp && mode != FormationLayoutAtRest && mode != FormationLayoutMob && mode != 9 && mode != 12) {
                if (mode == FormationLayoutTightLine || mode == FormationLayoutLooseLine) {
                    if (formation->anchorY < formation->previousY)
                        formation->direction = WalkerDirectionTop;
                    else if (formation->previousY < formation->anchorY)
                        formation->direction = WalkerDirectionBottom;
                } else if (mode == FormationLayoutTightLineTurned || mode == FormationLayoutLooseLineTurned) {
                    if (formation->anchorX < formation->previousX)
                        formation->direction = WalkerDirectionLeft;
                    else if (formation->previousX < formation->anchorX)
                        formation->direction = WalkerDirectionRight;
                } else if (mode == FormationLayoutColumn || mode == 5) {
                    if (dy < dx) {
                        if (formation->anchorX < formation->previousX)
                            formation->direction = WalkerDirectionLeft;
                        else if (formation->previousX < formation->anchorX)
                            formation->direction = WalkerDirectionRight;
                    } else {
                        if (formation->anchorY < formation->previousY)
                            formation->direction = WalkerDirectionTop;
                        else if (formation->previousY < formation->anchorY)
                            formation->direction = WalkerDirectionBottom;
                    }
                }
            }
        }
        formation->previousX = formation->anchorX;
        formation->previousY = formation->anchorY;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004F1CB0. */
void MonumentWorkerResetTravel(
    WalkerQueryRecord walkers[WalkerRecordCount],
    const int16_t *buildingIdGrid, int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    const int16_t buildingId =
        buildingIdGrid[walker->destinationGridOffset];
    walker->monumentAction120 = 1;
    walker->monumentFromBuilding = buildingId;
    walker->monumentFromPosition = 0;
    walker->monumentToBuilding = buildingId;
    walker->monumentToPosition = 0;
    walker->monumentTravelProgress = 1;
    walker->monumentTravelLength = 15;
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x004F2BA0. */
uint8_t MonumentWorkerRouteHasGap(
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int16_t *buildingIdGrid, int32_t walkerId,
    uint32_t pyramidStyle, const int32_t *regularPartCounts,
    const int32_t *styleFivePartCounts)
{
    const WalkerQueryRecord *walker = &walkers[walkerId];
    int32_t buildingId;
    int32_t root;
    int32_t partCount;
    int32_t remaining;
    int32_t partId;
    if (walker->slotLinkId <= 0) return 1;
    buildingId = buildingIdGrid[walker->destinationGridOffset];
    if (buildingId == 0 || buildings[buildingId].buildingType != Pyramid)
        return 1;
    remaining = walker->routeLength - walker->routeProgress;
    root = buildingId - buildings[buildingId].subtype;
    partCount = pyramidStyle == 5u ?
        styleFivePartCounts[buildings[root].pyramidSizeVariant] :
        regularPartCounts[buildings[root].pyramidSizeVariant];
    for (partId = root; partId < root + partCount; ++partId) {
        const int32_t owner = buildings[partId].pyramidWorkerId64;
        const WalkerQueryRecord *other = &walkers[owner];
        int32_t linkedId;
        int32_t delta;
        if (!((other->type == StoneMason && other->actionState == StonemasonActionWaiting) ||
              (other->type == Bricklayer && other->actionState == BricklayerActionWaiting)))
            continue;
        linkedId = other->leadingWalkerId;
        if (linkedId == 0) continue;
        other = &walkers[linkedId];
        if (other->type != Laborer || other->actionState != LaborerActionHaulingToPyramid ||
            other->slotLinkId <= 0) continue;
        delta = (other->routeLength - other->routeProgress) - remaining;
        if (delta < 0) delta = -delta;
        if (delta < 7) return 0;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00492360. */
int32_t CaravanLeaderOfDonkey(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    int32_t leaderId = walkers[walkerId].leadingWalkerId;
    if (walkers[leaderId].type == TradeCaravan) return leaderId;
    if (walkers[leaderId].type == CaravanDonkey)
        return walkers[leaderId].leadingWalkerId;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00462140. */
int32_t WalkerCountAssignedToBuilding(
    const WalkerQueryRecord *walkers, int32_t buildingId,
    uint32_t walkerType)
{
    int32_t count = 0;
    int32_t walkerId;
    for (walkerId = 1; walkerId < WalkerRecordCount; ++walkerId) {
        const WalkerQueryRecord *walker = &walkers[walkerId];
        if (walker->state == WalkerStateAlive && walker->type == walkerType &&
            walker->buildingId == buildingId) {
            ++count;
        }
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004B7920. */
void LegionDecreaseWalkerDamage(
    WalkerQueryRecord *walkers)
{
    int32_t walkerId;
    for (walkerId = 1; walkerId < WalkerRecordCount; ++walkerId) {
        WalkerQueryRecord *walker = &walkers[walkerId];
        if (walker->state == WalkerStateAlive && walker->type >= Archer &&
            walker->type <= Charioteer && walker->actionState == SoldierActionAtRest &&
            walker->damage != 0u) {
            --walker->damage;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA9A0. */
uint8_t WalkerTypeIsHerdAnimal(int32_t walkerType)
{
    /* Native 0x004EA9A0 returns AL: walker types 68..70 (birds to antelope). */
    return walkerType >= 0x44 && walkerType <= Antelope;
}

/* Complete C translation of Pharaoh.exe 0x004EAA10. */
int32_t HerdAnimalsCountActiveForBuilding(
    const WalkerQueryRecord *walkers, int32_t buildingId)
{
    int32_t id, count = 0;
    for (id = 1; id < WalkerRecordCount; ++id) {
        const WalkerQueryRecord *walker = &walkers[id];
        if (walker->state != WalkerStateUnused &&
            WalkerTypeIsHerdAnimal(walker->type) != 0 &&
            walker->herdTargetId60 == buildingId &&
            walker->actionState != WalkerActionDying && walker->actionState != AnimalActionKilled) {
            ++count;
        }
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004EAA60. */
int32_t HerdAnimalsCountActionForBuilding(
    const WalkerQueryRecord *walkers, int32_t buildingId,
    uint32_t actionState)
{
    int32_t id, count = 0;
    for (id = 1; id < WalkerRecordCount; ++id) {
        const WalkerQueryRecord *walker = &walkers[id];
        if (walker->state != WalkerStateUnused &&
            WalkerTypeIsHerdAnimal(walker->type) != 0 &&
            walker->herdTargetId60 == buildingId &&
            walker->actionState == actionState) {
            ++count;
        }
    }
    return count;
}

/* Complete logical-byte C translation of Pharaoh.exe 0x004A35E0. */
bool WalkerIsQueuedForFerry(
    const WalkerQueryRecord *walkers,
    const FerryQueueRecord *ferryQueues, int32_t walkerId)
{
    int32_t queueId;

    if (walkers[walkerId].actionState != WalkerActionWaitingForFerry) return true;
    for (queueId = 0; queueId < FerryQueueCount; ++queueId) {
        const FerryQueueRecord *record = &ferryQueues[queueId];
        if (record->queue.state != 0 &&
            RingQueueContains(&record->queue, walkerId)) {
            return true;
        }
    }
    return false;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004941B0. */
uint32_t SchoolchildUpdate(WalkerQueryRecord *walkers,
    int32_t walkerId, int32_t imageBase)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    const int16_t previousTicks = walker->waitTicks;
    walker->waitTicks = (int16_t)((uint16_t)previousTicks + 1u);
    if (previousTicks > 21) walker->state = WalkerStateDead;
    walker->imageId = (int32_t)((uint32_t)imageBase +
        (uint32_t)(int32_t)walker->waitTicks + 1u);
    return (uint32_t)walkerId * WalkerRecordSize;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004947A0. */
uint32_t WorkerUpdate(WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    const BuildingTypeRecord *home = &buildings[walker->buildingId];
    walker->terrainUsage = TerrainUsageRoads;
    walker->useCrossCountry = 0;
    walker->maxRoamLength = 0x180;
    if (home->state != BuildingStateInUse || home->walkerId != walkerId) walker->state = WalkerStateDead;
    return (uint32_t)walkerId * WalkerRecordSize;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004B3470. */
int32_t WalkerRouteFindFerryOnPath(
    const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,
    const int16_t *buildingIdGrid, const uint8_t *routePaths,
    const int32_t *directionDeltas, int32_t walkerId,
    int32_t ferryBuildingId)
{
    const WalkerQueryRecord *walker = &walkers[walkerId];
    int32_t routePosition = walker->routeProgress;
    int32_t tile = walker->gridOffset;
    const int32_t linkedBuildingId =
        buildings[ferryBuildingId].linkedFerryBuildingId;

    while (routePosition < walker->routeLength) {
        const int32_t tileBuildingId = buildingIdGrid[tile];
        if (buildings[tileBuildingId].buildingType == FerryLanding &&
            tileBuildingId == linkedBuildingId) {
            if (buildings[ferryBuildingId].numWorkers > 0 &&
                buildings[linkedBuildingId].numWorkers > 0) return 1;
            return 0;
        }
        tile += directionDeltas[
            routePaths[walker->slotLinkId * 500 + routePosition]];
        ++routePosition;
    }
    return 2;
}

/* Complete C translation of Pharaoh.exe 0x004B63D0. */
int32_t WalkerActionIs6_7_22Or23(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    uint32_t action = walkers[walkerId].actionState;
    return action == 6u || action == 7u || action == 22u || action == 23u;
}

/* Complete C translation of Pharaoh.exe 0x004B8330. */
int32_t WarshipStrength(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    return walkers[walkerId].hitPoints / 10;
}

/* Complete C translation of Pharaoh.exe 0x004BD250. */
void WalkerSetStateDead(
    WalkerQueryRecord *walkers, int32_t walkerId)
{
    walkers[walkerId].state = WalkerStateDead;
}

/* Complete C translation of Pharaoh.exe 0x0049B390. */
void FigureSeagullsAction(
    WalkerQueryRecord *walkers, int32_t currentWalkerId)
{
    WalkerQueryRecord *walker = &walkers[currentWalkerId];
    walker->terrainUsage = TerrainUsageAny;
    walker->isGhost = 1;
    walker->useCrossCountry = 1;
}

/* Complete C translation of Pharaoh.exe 0x004620C0. */
void BoatInitTransport(WalkerQueryRecord *walkers,
    int32_t walkerId, const WalkerTypeProperties *properties)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    const WalkerTypeProperties *type = &properties[walker->type];
    walker->transportState124 = 0;
    walker->hitPoints = type->maximumDamage;
    walker->maximumHitPoints = type->maximumDamage;
    walker->transportState130 = 0;
    walker->movementSpeed = type->speed;
    walker->transportState154 = 0;
}

/* Complete C translation of Pharaoh.exe 0x004A5A20. */
int32_t WarshipFindTargetAt(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t gridOffset, int32_t excludedWalkerId)
{
    int32_t walkerId = walkerIdGrid[gridOffset];
    while (walkerId != 0) {
        if (walkerId != excludedWalkerId) {
            uint8_t type = walkers[walkerId].type;
            if (type == EnemyTransport || type == EnemyWarship ||
                type == EgyptianWarship || type == EgyptianTransport) {
                return walkerId;
            }
        }
        walkerId = walkers[walkerId].nextWalkerIdOnSameTile;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004A5A80. */
int32_t WarshipFindRamTarget(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t gridStart, int32_t walkerId)
{
    /* The native switch adds one tile step of the 228-wide grid. */
    static const int32_t directionDeltas[8] = {
        -228, -227, 1, 229, 228, 227, -1, -229
    };
    const WalkerQueryRecord *walker = &walkers[walkerId];
    const uint8_t direction = walker->direction;
    int32_t gridOffset;
    int32_t targetId;

    if (direction > 7u) {
        return 0;
    }
    gridOffset = gridStart + walker->x + walker->y * 228;
    targetId = WarshipFindTargetAt(
        walkers, walkerIdGrid, gridOffset, walkerId);
    if (targetId == 0) {
        targetId = WarshipFindTargetAt(walkers, walkerIdGrid,
            gridOffset + directionDeltas[direction], walkerId);
    }
    return targetId;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004B56D0. */
int32_t WalkerFindCombatTargetOnTile(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t walkerId)
{
    int32_t candidateId = walkerIdGrid[walkers[walkerId].gridOffset];
    while (candidateId > 0) {
        const WalkerQueryRecord *candidate = &walkers[candidateId];
        if (candidate->actionState != WalkerActionDying) {
            const uint8_t type = candidate->type;
            if ((type >= EnemyArcher && type <= KingdomSoldier) ||
                (type == IndigenousNative && candidate->actionState == IndigenousNativeActionGoingToAlert) ||
                type == Crocodile || type == Hyena || type == Scorpion ||
                type == Asp || type == Lion || type == Hippo ||
                type == Mummy || type == BedouinInfantry || type == EgyptianWarship ||
                type == EgyptianTransport || type == EnemyWarship || type == EnemyTransport)
                return candidateId;
        }
        candidateId = candidate->nextWalkerIdOnSameTile;
    }
    return 0;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004B5770. */
int32_t WalkerFindProjectileVictimOnTile(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t walkerId)
{
    int32_t candidateId = walkerIdGrid[walkers[walkerId].gridOffset];
    while (candidateId > 0) {
        const WalkerQueryRecord *candidate = &walkers[candidateId];
        const uint8_t type = candidate->type;
        if (candidate->actionState != WalkerActionDying && type != WalkerNone && type != Explosion &&
            type != StandardBearer && type != MapFlag && type != Flotsam &&
            (type < IndigenousNative || type > FerryBoat) && type < Carpenter)
            return candidateId;
        candidateId = candidate->nextWalkerIdOnSameTile;
    }
    return 0;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004998F0. */
int32_t WalkerFindNearestUnassignedSoldier(
    const WalkerQueryRecord *walkers, int32_t x, int32_t y,
    uint32_t *bestDistance, uint32_t *distanceDx, uint32_t *distanceDy)
{
    int32_t walkerId, result = 0;
    *bestDistance = 10000;
    for (walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        const WalkerQueryRecord *walker = &walkers[walkerId];
        uint32_t distance;
        const int32_t walkerX = walker->x;
        const int32_t walkerY = walker->y;
        if (walker->state != WalkerStateAlive || walker->actionState == WalkerActionDying ||
            walker->targetId084 != 0 || walker->type < Archer ||
            walker->type > Charioteer) continue;
        *distanceDx = walkerX < x
            ? (uint32_t)x - (uint32_t)walkerX
            : (uint32_t)walkerX - (uint32_t)x;
        *distanceDy = walkerY < y
            ? (uint32_t)y - (uint32_t)walkerY
            : (uint32_t)walkerY - (uint32_t)y;
        distance = *distanceDy;
        if ((int32_t)*distanceDy <= (int32_t)*distanceDx)
            distance = *distanceDx;
        if ((int32_t)distance < (int32_t)*bestDistance) {
            *bestDistance = distance;
            result = walkerId;
        }
    }
    if (result == 0) {
        for (walkerId = 1; walkerId < WalkerRecordCount;
             ++walkerId) {
            const WalkerQueryRecord *walker = &walkers[walkerId];
            if (walker->state == WalkerStateAlive && walker->actionState != WalkerActionDying &&
                walker->type >= Archer && walker->type <= Charioteer)
                return walkerId;
        }
    }
    return result;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00496640.
 * The fixed loop is the native assertion behavior, not a polling loop. */
int32_t BuyerAssertNoPredecessor(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    if (walkers[walkerId].leadingWalkerId != 0) {
        for (;;) {
        }
    }
    return walkerId;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00495A40. */
int32_t TradeShipCanLeaveDock(
    WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId)
{
    WalkerQueryRecord *ship = &walkers[walkerId];
    const BuildingTypeRecord *dock =
        &buildings[ship->entertainmentBuildingId];
    int32_t slot;
    if (dock->state != BuildingStateInUse ||
        (dock->buildingType != Dock && dock->buildingType != DockUp) ||
        dock->numWorkers <= 0)
        return 1;
    for (slot = 0; slot < 3; ++slot) {
        const int32_t queuedId = dock->dockWalkerIds[slot];
        if (queuedId != 0 && walkers[queuedId].state == WalkerStateAlive &&
            walkers[queuedId].actionState != DockerActionIdle)
            return 0;
    }
    ++ship->dockWaitTicks;
    if (ship->dockWaitTicks < 10) return 0;
    ship->dockWaitTicks = 11;
    return 1;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00495B60. */
int32_t TradeShipDockActivity(
    const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId)
{
    const WalkerQueryRecord *ship = &walkers[walkerId];
    const BuildingTypeRecord *dock =
        &buildings[ship->entertainmentBuildingId];

    if (dock->state != BuildingStateInUse ||
        (dock->buildingType != Dock && dock->buildingType != DockUp)) {
        return 1;
    }
    for (int32_t slot = 0; slot < 3; ++slot) {
        const int32_t queuedId = dock->dockWalkerIds[slot];
        if (queuedId == 0 || walkers[queuedId].state != WalkerStateAlive) continue;
        switch (walkers[queuedId].actionState) {
            case TradeShipActionToDock: case TradeShipActionToWaitingPoint: case 14: case 15:
                return 1;
            case TradeShipActionDocked: case TradeShipActionAtWaitingPoint: case TradeShipActionLeaving: case 16:
                return 2;
            default:
                break;
        }
    }
    return 0;
}




/* Complete full-EAX C translation of Pharaoh.exe 0x004B5830. */
int32_t WalkerEnemyNearBuildingSite(
    const WalkerQueryRecord *walkers,
    int32_t firstX, int32_t firstY, int32_t secondX, int32_t secondY)
{
    int32_t walkerId;
    for (walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        const WalkerQueryRecord *walker = &walkers[walkerId];
        int32_t dx, dy;
        if (walker->state != WalkerStateAlive ||
            !((walker->type >= EnemyArcher && walker->type <= KingdomSoldier) ||
              walker->type == BedouinInfantry)) continue;
        dx = walker->x < firstX ? firstX - walker->x : walker->x - firstX;
        dy = walker->y < firstY ? firstY - walker->y : walker->y - firstY;
        if (dx <= 12 && dy <= 12) return 1;
        dx = walker->x < secondX ? secondX - walker->x : walker->x - secondX;
        dy = walker->y < secondY ? secondY - walker->y : walker->y - secondY;
        if (dx <= 12 && dy <= 12) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B7510. */
void WalkerKillTowerSentriesAt(
    WalkerQueryRecord *walkers, int32_t x, int32_t y,
    uint32_t *distanceDx, uint32_t *distanceDy)
{
    int32_t walkerId;
    for (walkerId = 0; walkerId < WalkerRecordCount;
         ++walkerId) {
        WalkerQueryRecord *walker = &walkers[walkerId];
        uint32_t distance;
        int32_t walkerX, walkerY;
        if (walker->state != WalkerStateAlive || walker->type != Sentry ||
            walker->actionState == WalkerActionDying) continue;
        walkerX = walker->x;
        walkerY = walker->y;
        if (x < walkerX) *distanceDx = (uint32_t)walkerX - (uint32_t)x;
        else if (walkerX < x) *distanceDx = (uint32_t)x - (uint32_t)walkerX;
        else *distanceDx = 0;
        if (y < walkerY) *distanceDy = (uint32_t)walkerY - (uint32_t)y;
        else if (walkerY < y) *distanceDy = (uint32_t)y - (uint32_t)walkerY;
        else *distanceDy = 0;
        distance = *distanceDy;
        if ((int32_t)*distanceDy <= (int32_t)*distanceDx)
            distance = *distanceDx;
        if ((int32_t)distance <= 1) walker->state = WalkerStateDead;
    }
}

/* Concrete borrowed type WORDs; the stride is2 for the old API or264 for
 * the actual building pool. Both adapters execute the same query bodies. */
/* The native indexes the pool with the sign-extended grid WORD (movsx). */
static int16_t MonumentTypeField(const int16_t *first,size_t stride,int32_t id)
{ return *(const int16_t *)((const uint8_t *)first+(ptrdiff_t)id*(ptrdiff_t)stride); }

/* Complete C translation of Pharaoh.exe 0x00420500. */
uint8_t SphinxWalkerIsWorkingOnBorrowed(
    const WalkerQueryRecord *walkers, const int16_t *buildingIdGrid,
    const int16_t *buildingTypes,size_t buildingTypeStride,uint32_t walkerType)
{
    int32_t walkerId;
    for (walkerId = 1; walkerId < WalkerRecordCount; ++walkerId) {
        const WalkerQueryRecord *walker = &walkers[walkerId];
        if (walker->state == WalkerStateAlive && walker->type == walkerType &&
            MonumentTypeField(buildingTypes,buildingTypeStride,buildingIdGrid[
                walker->destinationGridOffset]) == 0xd2) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004E60F0. */
uint8_t ObeliskWalkerIsWorkingOnBorrowed(
    const WalkerQueryRecord *walkers, const int16_t *buildingIdGrid,
    const int16_t *buildingTypes,size_t buildingTypeStride,uint32_t walkerType,
    int32_t buildingId)
{
    int32_t walkerId;
    /* As 0x004E60F0: per matching walker, read its destination's building id,
       then test the obelisk's own type, then compare the ids. */
    for (walkerId = 1; walkerId < WalkerRecordCount; ++walkerId) {
        const WalkerQueryRecord *walker = &walkers[walkerId];
        if (walker->state == WalkerStateAlive && walker->type == walkerType) {
            /* volatile: the native reads the grid before the type test. */
            const int32_t destination =
                *(const volatile int16_t *)&buildingIdGrid[walker->destinationGridOffset];
            const int16_t type = MonumentTypeField(buildingTypes,
                buildingTypeStride, buildingId);
            if ((type == SmallObelisk || type == LargeObelisk) && buildingId == destination)
                return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B1D10. */
int32_t DirectionIsSameOrAdjacent(int32_t first, int32_t second)
{
    int32_t previous, next;
    if (first == second) return 1;
    previous = (int32_t)((uint32_t)second - 1u);
    if (previous < 0) previous = 7;
    if (first == previous) return 1;
    next = (int32_t)((uint32_t)second + 1u);
    if (next > 7) next = 0;
    return first == next;
}

/* Complete C translations of Pharaoh.exe 0x004B5570 and 0x004B55B0. */
int32_t WalkerFindLinkedType77(
    const WalkerQueryRecord *walkers, const int16_t *heads,
    int32_t headIndex)
{
    int32_t walkerId = heads[headIndex];
    while (walkerId != 0) {
        if (walkers[walkerId].type == Transport) return walkerId;
        walkerId = walkers[walkerId].nextWalkerIdOnSameTile;
    }
    return 0;
}

int32_t WalkerFindLinkedType78(
    const WalkerQueryRecord *walkers, const int16_t *heads,
    int32_t headIndex)
{
    int32_t walkerId = heads[headIndex];
    while (walkerId != 0) {
        if (walkers[walkerId].type == Warship) return walkerId;
        walkerId = walkers[walkerId].nextWalkerIdOnSameTile;
    }
    return 0;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00495D70. */
uint8_t WalkerHasAnyValueBc(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    int32_t index;
    for (index = 0; index < 4; ++index)
        if (walkers[walkerId].buyerAmounts[index] != 0) return 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B3250. */
void WalkerDetachSlotLink(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId)
{
    const int16_t slot = walkers[walkerId].slotLinkId;
    if (slot > 0) {
        if (slotWalkers[slot] == walkerId) slotWalkers[slot] = 0;
        walkers[walkerId].slotLinkId = 0;
    }
}

/* Complete two-callee C translation of Pharaoh.exe 0x004AD350. */
void EnemyTransportWait(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t *moving, int16_t riverExitX,
    int16_t riverExitY,
    WaterFarthestOnLine waterFarthestOnLine, void *userData)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    int32_t x;
    int32_t y;
    walker->isGhost = 0;
    *moving = 0;
    walker->waitTicks = (int16_t)((uint16_t)walker->waitTicks - 1u);
    if (walker->waitTicks > 0) return;
    walker->waitTicks = 0;
    walker->sourceX = walker->x;
    walker->sourceY = walker->y;
    if (walker->transportState130 != 0u) {
        (void)waterFarthestOnLine(userData, walker->x, walker->y,
            walker->shipLandingX, walker->shipLandingY, &x, &y);
        walker->destinationX = (int16_t)x;
        walker->destinationY = (int16_t)y;
        walker->actionState = InvaderTransportActionLanding;
        WalkerDetachSlotLink(walkers, slotWalkers, walkerId);
        return;
    }
    walker->destinationX = riverExitX;
    walker->destinationY = riverExitY;
    walker->actionState = InvaderTransportActionLeaving;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004AE1F0. */
void EnemyWarshipWait(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int16_t riverEntryX, int16_t riverEntryY)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    walker->waitTicks = (int16_t)((uint16_t)walker->waitTicks - 1u);
    if (walker->waitTicks > 0) return;
    walker->waitTicks = 0;
    walker->isGhost = 0;
    walker->sourceX = walker->x;
    walker->sourceY = walker->y;
    walker->destinationX = riverEntryX;
    walker->destinationY = riverEntryY;
    walker->actionState = InvaderWarshipActionPatrolling;
    WalkerDetachSlotLink(walkers, slotWalkers, walkerId);
}

/* Complete two-callee C translation of Pharaoh.exe 0x004AE270. */
void EnemyWarshipMove(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t *moving,
    ShipMove shipMove, void *userData)
{
    WalkerQueryRecord *const walker = &walkers[walkerId];
    shipMove(userData, walkerId, 0);
    *moving = 1;
    walker->isGhost = 0;
    if (walker->direction == WalkerDirectionReroute || walker->direction == WalkerDirectionLost) {
        WalkerDetachSlotLink(walkers, slotWalkers, walkerId);
    }
}

/* Complete two-callee C translation of Pharaoh.exe 0x004AEC80. */
void EnemyWarshipLeave(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t currentWalkerId, int32_t *moving,
    ShipMove shipMove, void *userData)
{
    WalkerQueryRecord *const current = &walkers[currentWalkerId];
    shipMove(userData, walkerId, 0);
    *moving = 1;
    if (current->direction == WalkerDirectionReroute) {
        WalkerDetachSlotLink(
            walkers, slotWalkers, currentWalkerId);
        return;
    }
    if (current->direction == WalkerDirectionLost || current->direction == WalkerDirectionArrived) {
        current->state = 2;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A34B0. */
int32_t WalkerFormationPositiveCount(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    const FormationValueRow *formationValues)
{
    int32_t index, count = 0;
    const int32_t formation = walkers[walkerId].formationId;
    for (index = 0; index < 4; ++index)
        if (formationValues[formation][index] > 0) ++count;
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004B1D50. */
void WalkerWaitTick(
    WalkerQueryRecord *walkers, int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    if (walker->waitTicks < 0) walker->waitTicks = 0;
    ++walker->waitTicks;
    if (walker->waitTicks > 0x7f) {
        walker->waitTicks = 0x7f;
        walker->state = WalkerStateDead;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00492580. */
void ProtestorAction(WalkerQueryRecord *walkers,
    int32_t walkerId, const uint8_t *corpseFrameOffsets,
    int32_t corpseImageBase, int32_t protestorImageBase)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    walker->terrainUsage = TerrainUsageRoads;
    ++walker->animationFrame;
    if (walker->animationFrame >= 64u) walker->animationFrame = 0;
    walker->cartImageId = 0;
    if (walker->actionState == WalkerActionDying)
        WalkerWaitTick(walkers, walkerId);
    walker = &walkers[walkerId];
    walker->waitTicks = (int16_t)((uint16_t)walker->waitTicks + 1u);
    if (walker->waitTicks > 200) {
        walker->state = WalkerStateDead;
        walker->animationFrame = 0;
    }
    if (walker->actionState == WalkerActionDying) {
        walker->imageId = corpseImageBase +
            corpseFrameOffsets[walker->waitTicks / 2];
    } else {
        walker->imageId = protestorImageBase +
            (int32_t)walker->animationFrame * 8;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A34F0. */
int32_t WalkerFindChainType55(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    int32_t *depth)
{
    int32_t links = 0;
    int32_t linkedId = walkers[walkerId].leadingWalkerId;
    *depth = 1;
    do {
        if (walkers[linkedId].type == Laborer) return linkedId;
        ++links;
        ++*depth;
        linkedId = walkers[linkedId].leadingWalkerId;
    } while (links < 8);
    return 0;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B54F0. */
int32_t WalkerChainCount(
    const WalkerQueryRecord *walkers, const int16_t *walkerIds,
    int32_t gridOffset)
{
    int32_t count = 0;
    int32_t walkerId = walkerIds[gridOffset];
    while (walkerId != 0) {
        ++count;
        walkerId = walkers[walkerId].nextWalkerIdOnSameTile;
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004BC620. */
int32_t WalkerNthActivePlayerType78(
    const WalkerQueryRecord *walkers, int32_t ordinal,
    uint8_t currentPlayer)
{
    int32_t id, found = 1;
    for (id = 1; id < WalkerRecordCount; ++id) {
        if (walkers[id].state != WalkerStateUnused && walkers[id].type == Warship &&
            walkers[id].owner == currentPlayer) {
            if (found == ordinal) return id;
            ++found;
        }
    }
    return 0;
}




/* Complete C translation of Pharaoh.exe 0x004B8AA0. */
void WalkerRecountPlayerNavalTypes(
    const WalkerQueryRecord *walkers, uint32_t currentPlayer,
    uint8_t *type77Count, uint8_t *type78Count,
    uint8_t *flaggedType78Count)
{
    int32_t walkerId;
    *flaggedType78Count = 0;
    *type78Count = 0;
    *type77Count = 0;
    for (walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        const WalkerQueryRecord *walker = &walkers[walkerId];
        if (walker->state == WalkerStateUnused || walker->owner != currentPlayer) continue;
        if (walker->type == Warship) {
            ++*type78Count;
            if (((const uint8_t *)walker)[2] != 0) ++*flaggedType78Count;
        } else if (walker->type == Transport) {
            ++*type77Count;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004D3CC0. */
void WalkerSaveType78Sources(WalkerQueryRecord *walkers)
{
    int32_t id;
    for (id = 1; id < WalkerRecordCount; ++id) {
        WalkerQueryRecord *w = &walkers[id];
        if (w->type == Warship && w->state == WalkerStateAlive && w->actionState != WalkerActionDying) {
            w->savedSourceX = w->x;
            w->savedSourceY = w->y;
        }
    }
}

/* Complete logical-byte translation of Pharaoh.exe 0x004EAAC0. */
uint8_t AnimalIsAmphibiousClimate(
    uint8_t isPrey, uint8_t climate, int16_t predatorKind,
    const uint8_t *preyTable, const uint8_t *predatorTable)
{
    if (isPrey != 0) return preyTable[(uint32_t)climate * 0x30u];
    return predatorTable[
        ((int32_t)predatorKind + (int32_t)climate * 2) * 0x30];
}

/* Complete C translation of Pharaoh.exe 0x0043EEB0. */
int32_t MinimapWalkerShipKind(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    while (walkerId != 0) {
        const uint8_t type = walkers[walkerId].type;
        if (type == Warship || type == Transport || type == FishingBoat ||
            type == FerryBoat || type == TradeShip) return 1;
        if (type == EnemyWarship || type == EnemyTransport || type == EgyptianWarship || type == EgyptianTransport) return 2;
        walkerId = walkers[walkerId].nextWalkerIdOnSameTile;
    }
    return 0;
}

void WalkerSinkAllShips(
    WalkerQueryRecord *walkers, BuildingTypeRecord *buildings)
{
    int32_t walkerId;
    for (walkerId = 1; walkerId < WalkerRecordCount; ++walkerId) {
        WalkerQueryRecord *ship = &walkers[walkerId];
        if (ship->state == WalkerStateAlive &&
            (ship->type == FishingBoat || ship->type == Transport || ship->type == Warship)) {
            const int32_t buildingId = ship->buildingId;
            ship->buildingId = 0;
            ship->type = Shipwreck;
            ship->waitTicks = 0;
            buildings[buildingId].runtimeValueB4 = 0;
        }
    }
}

int32_t DeliveryBoyFindBuyer(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    int32_t depth;
    int32_t current = walkers[walkerId].leadingWalkerId;
    for (depth = 0; depth < 8; ++depth) {
        if (walkers[current].type == BazaarBuyer) return current;
        current = walkers[current].leadingWalkerId;
    }
    return 0;
}

/* The native distance stores both axis deltas in the shared distance
   globals before it returns the larger one. */
static int32_t WalkerChebyshevDistance(
    int32_t x1, int32_t y1, int32_t x2, int32_t y2,
    int32_t *distanceDx, int32_t *distanceDy)
{
    *distanceDx = x1 < x2 ? x2 - x1 : x1 - x2;
    *distanceDy = y1 < y2 ? y2 - y1 : y1 - y2;
    return *distanceDx < *distanceDy ? *distanceDy : *distanceDx;
}

int32_t WarshipFindEnemyAt(
    const WalkerQueryRecord *walkers,
    const WalkerTypeProperties *properties, int32_t currentWalkerId,
    int32_t x, int32_t y, int32_t range,
    int32_t *resultX, int32_t *resultY, int32_t *bestDistance,
    int32_t *distanceDx, int32_t *distanceDy)
{
    int32_t candidateId;
    int32_t bestId = 0;
    int32_t bestScore = 0;
    *bestDistance = range;
    for (candidateId = 1; candidateId < WalkerRecordCount;
         ++candidateId) {
        const WalkerQueryRecord *candidate = &walkers[candidateId];
        int32_t distance;
        int32_t score;
        if (candidate->state != WalkerStateAlive || candidate->actionState == WalkerActionDying) continue;
        switch (candidate->type) {
            case EnemyArcher: case EnemyInfantry: case EnemyChariot: case EgyptianInfantry: case EgyptianArcher: case EgyptianChariot: case BedouinInfantry:
                distance = WalkerChebyshevDistance(x, y, candidate->x, candidate->y,
                    distanceDx, distanceDy);
                if (distance > properties[walkers[currentWalkerId].type].missileRange)
                    continue;
                score = 17;
                break;
            case EnemyTransport: case EgyptianTransport:
                score = candidate->transportState130 != 0 ? 25 : 10;
                distance = WalkerChebyshevDistance(x, y, candidate->x, candidate->y,
                    distanceDx, distanceDy);
                break;
            case EnemyWarship: case EgyptianWarship:
                distance = WalkerChebyshevDistance(x, y, candidate->x, candidate->y,
                    distanceDx, distanceDy);
                score = 15;
                break;
            default:
                continue;
        }
        if (score - distance > bestScore - *bestDistance) {
            bestId = candidateId;
            bestScore = score;
            *bestDistance = distance;
        }
    }
    if (bestId == 0) return 0;
    *resultY = walkers[bestId].y;
    *resultX = walkers[bestId].x;
    return bestId;
}

int32_t WarshipFindEnemy(
    const WalkerQueryRecord *walkers,
    const WalkerTypeProperties *properties, int32_t walkerId,
    int32_t range, int32_t *resultX, int32_t *resultY,
    int32_t *bestDistance, int32_t *distanceDx, int32_t *distanceDy)
{
    return WarshipFindEnemyAt(walkers, properties, walkerId,
        (int32_t)walkers[walkerId].x, (int32_t)walkers[walkerId].y, range,
        resultX, resultY, bestDistance, distanceDx, distanceDy);
}

/* Complete full-EAX leaf translation of Pharaoh.exe 0x0048B320. */
int32_t CartResourceSpriteGroup(int32_t resourceKind)
{
    if (resourceKind >= 1 && resourceKind <= Granite)
        return 0x74 + resourceKind;
    switch (resourceKind) {
        case Chariots: return 0x90;
        case Copper: return 0x92;
        case Sandstone: return 0x93;
        case Oil: return 0x2a2;
        case Henna: return 0x2a3;
        case Paint: return 0x2a4;
        case Lamps: return 0x2a5;
        case Marble: return 0x2a6;
        default: return 0x74;
    }
}

enum WalkerTextNameGroup {
    NameCitizen = 254,
    NameHomeless = 255,
    NameLaborer = 256,
    NamePatrician = 257,
    NameHunter = 258,
    NameMarket = 259,
    NameDeliveryBoy = 260,
    NameTradeShip = 261,
    NameTradeCaravan = 262,
    NameEntertainer = 263,
    NameMusician = 264,
    NameDancer = 265,
    NameTeacher = 271,
    NameHealthWorker = 272,
    NameEmbalmer = 273,
    NameFireman = 274,
    NameArchitect = 275,
    NameConstable = 276,
    NameTaxCollector = 277,
    NameMagistrate = 278,
    NameFerryBoat = 279,
    NameTowerSentry = 280,
    NameEnemyType7 = 281,
    NameEnemyType6 = 282,
    NameEnemyType5 = 283,
    NameEnemyType4 = 284,
    NameEnemyType0 = 285,
    NameEnemyType2 = 286,
    NameEnemyType1 = 287,
    NameEnemyType3 = 288,
    NameEnemyShip = 289,
    NameBedouin = 290,
    NameEnemyExtraFirst = 300,
    NameEnemyExtraLast = 303
};

static int32_t *WalkerNameCounter(
    WalkerNameCounters *counters, int32_t group)
{
    if (group >= NameEnemyExtraFirst)
        return &counters->bySlot[NameEnemyExtraLast - group];
    return &counters->bySlot[294 - group];
}

static void WalkerAssignName(WalkerQueryRecord *walker,
    WalkerNameCounters *counters, int32_t group, int32_t count)
{
    int32_t *counter = WalkerNameCounter(counters, group);
    walker->nameId = (int16_t)*counter;
    walker->nameGroup = group;
    ++*counter;
    if (*counter >= count) *counter = 0;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B5AF0. */
void WalkerNameSet(
    WalkerQueryRecord *walkers,
    const FormationTotalsRecord formations[50],
    WalkerNameCounters *counters, int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    switch (walker->type) {
        case Explosion: case StandardBearer: case Creature: case Seagulls: case ChariotRacer: case FishWalker: case Showman:
            return;

        case Immigrant: case Emigrant: case DeliveryMan: case Citizen: case Warehouseman: case Worker: case Docker:
        case EgyptianInfantry: case EgyptianArcher: case EgyptianChariot: case Lumberjack: case Carpenter: case Bricklayer: case StoneMason:
        case Laborer: case WaterCarrier: case ReedGathererWalker: case SledPuller: case PlaguedCitizen: case TombArtisan:
            WalkerAssignName(walker, counters, NameCitizen, 128);
            return;
        case Homeless:
            WalkerAssignName(walker, counters, NameHomeless, 32);
            return;
        case TaxCollectorWalker:
            WalkerAssignName(walker, counters, NameTaxCollector, 16);
            return;
        case Architect:
            WalkerAssignName(walker, counters, NameArchitect, 16);
            return;
        case Fireman:
            WalkerAssignName(walker, counters, NameFireman, 16);
            return;
        case Juggler: case SenetPlayer: case Zookeeper:
            WalkerAssignName(walker, counters, NameEntertainer, 32);
            return;
        case Musician:
            WalkerAssignName(walker, counters, NameMusician, 32);
            return;
        case Dancer:
            WalkerAssignName(walker, counters, NameDancer, 16);
            return;
        case TradeCaravan: case CaravanDonkey:
            WalkerAssignName(walker, counters, NameTradeCaravan, 16);
            return;
        case TradeShip:
            WalkerAssignName(walker, counters, NameTradeShip, 16);
            return;
        case Protester: case Criminal:
            WalkerAssignName(walker, counters, NameLaborer, 16);
            return;
        case BazaarTrader: case BazaarBuyer:
            WalkerAssignName(walker, counters, NameMarket, 32);
            return;
        case Teacher: case Librarian:
            WalkerAssignName(walker, counters, NameTeacher, 32);
            return;
        case DentistWalker: case PhysicianWalker: case Herbalist:
            WalkerAssignName(walker, counters, NameHealthWorker, 32);
            return;
        case Embalmer:
            WalkerAssignName(walker, counters, NameEmbalmer, 16);
            return;
        case Scribe:
            WalkerAssignName(walker, counters, NamePatrician, 32);
            return;
        case Sentry:
            WalkerAssignName(walker, counters, NameTowerSentry, 32);
            return;
        case EnemyArcher: case EnemyInfantry: case EnemyChariot: {
            static const int16_t groups[12] = {
                NameEnemyType0, NameEnemyType1,
                NameEnemyType2, NameEnemyType3,
                NameEnemyType4, NameEnemyType5,
                NameEnemyType6, NameEnemyType7,
                300, 301, 302, 303
            };
            const int32_t enemyType =
                formations[walker->herdTargetId60].enemyType;
            if (enemyType < 0 || enemyType >= 12) {
                walker->nameId = -1;
                walker->nameGroup = -1;
            } else {
                WalkerAssignName(walker, counters, groups[enemyType],
                    enemyType == 3 ? 17 : 16);
            }
            return;
        }
        case DeliveryBoy:
            WalkerAssignName(walker, counters, NameDeliveryBoy, 16);
            return;
        case Hunter:
            WalkerAssignName(walker, counters, NameHunter, 16);
            return;
        case FerryBoat:
            WalkerAssignName(walker, counters, NameFerryBoat, 16);
            return;
        case Constable:
            WalkerAssignName(walker, counters, NameConstable, 16);
            return;
        case Magistrate:
            WalkerAssignName(walker, counters, NameMagistrate, 16);
            return;
        case EnemyTransport: case EnemyWarship: case EgyptianWarship: case EgyptianTransport:
            WalkerAssignName(walker, counters, NameEnemyShip, 16);
            return;
        case BedouinInfantry:
            WalkerAssignName(walker, counters, NameBedouin, 16);
            return;
        default:
            walker->nameGroup = -2;
            return;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x0046F120. */
void FerryPathsClearAll(
    FerryPathRecord paths[FerryQueueCount])
{
    MemoryFillBytes((uint32_t *)(void *)paths,
        (uint32_t)(sizeof(*paths) * FerryQueueCount), 0);
}

/* Complete typed translation of Pharaoh.exe 0x0046F140. Slot zero is
 * reserved by the native ferry-route table. */
int32_t FerryPathAllocate(
    FerryPathRecord paths[FerryQueueCount])
{
    for (int32_t pathId = 1;
         pathId < FerryQueueCount; ++pathId) {
        if (paths[pathId].active == 0u) {
            MemoryFillBytes(
                (uint32_t *)(void *)&paths[pathId], sizeof(paths[pathId]), 0);
            paths[pathId].active = 1;
            return pathId;
        }
    }
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0046EFB0. */
void FerryQueuesClearAll(
    FerryQueueRecord queues[FerryQueueCount])
{
    MemoryFillBytes((uint32_t *)(void *)queues,
        (uint32_t)(sizeof(*queues) * FerryQueueCount), 0);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004AD340. */
void EnemyShipSink(
    WalkerQueryRecord *walkers, int32_t walkerId)
{
    WalkerWaitTick(walkers, walkerId);
}

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004A3540. */
int32_t WalkerTrainLeader(
    const WalkerQueryRecord *walkers, int32_t walkerId)
{
    return WalkerFindChainType55(walkers, walkerId, &walkerId);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00495D30. */
void BuyerReturnHome(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int16_t *slotWalkers, int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    walker->actionState = MarketBuyerActionReturnHome;
    walker->destinationX = walker->sourceX;
    walker->destinationY = walker->sourceY;
    WalkerDetachSlotLink(walkers, slotWalkers, walkerId);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B4760. */
void WalkerInitScenario(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t *highestId, int32_t *clearedCounter)
{
    int32_t walkerId;
    for (walkerId = 0; walkerId < WalkerRecordCount; ++walkerId)
        MemoryFillBytes((uint32_t *)(void *)&walkers[walkerId],
            sizeof(walkers[walkerId]), 0);
    *highestId = 0;
    *clearedCounter = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B8290. */
void FormationClearAll(
    FormationTotalsRecord formations[50], int32_t *lastIdInUse,
    int32_t *reservedCount, int32_t *legionCount)
{
    int32_t formationId;
    for (formationId = 0; formationId < 50; ++formationId)
        MemoryFillBytes((uint32_t *)(void *)&formations[formationId],
            sizeof(formations[formationId]), 0);
    *lastIdInUse = 0;
    *reservedCount = 0;
    *legionCount = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B1DA0. */
void WalkerCombatResumeActivityAfterAttack(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int16_t *slotWalkers, int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    walker->combatFlag08b = 0;
    walker->actionState = walker->actionStateBefore6_7;
    walker->combatValue090 = 0;
    walker->combatValue08c = 0;
    walker->combatValue08e = 0;
    WalkerDetachSlotLink(walkers, slotWalkers, walkerId);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004BF920. */
void LaborerArriveAtFarm(
    WalkerQueryRecord walkers[WalkerRecordCount],
    BuildingTypeRecord *buildings,
    const BuildingModelRecord *models,
    int32_t cityLocustsCountdown, int32_t walkerId)
{
    WalkerQueryRecord *const walker = &walkers[walkerId];
    const int32_t destinationId = walker->entertainmentBuildingId;
    const int32_t sourceId = walker->buildingId;

    if (!BuildingIsFarm(buildings, destinationId)) {
        buildings[sourceId].runtimeValueA8 = 0x20;
        return;
    }

    walker->state = WalkerStateDead;
    if (cityLocustsCountdown != 0) return;

    buildings[sourceId].runtimeValueA7 = 0x20;
    buildings[destinationId].runtimeValueA7 = 0x60;
    ++buildings[destinationId].runtimeValueA6;
    buildings[destinationId].runtimeValueB4 = 0;
    buildings[destinationId].numWorkers = (int16_t)
        models[buildings[destinationId].buildingType].laborers;
}

uint8_t SphinxWalkerIsWorkingOn(
    const WalkerQueryRecord *walkers,const int16_t *grid,
    const int16_t *types,uint32_t walkerType)
{ return SphinxWalkerIsWorkingOnBorrowed(walkers,grid,types,sizeof(*types),walkerType); }
uint8_t ObeliskWalkerIsWorkingOn(
    const WalkerQueryRecord *walkers,const int16_t *grid,
    const int16_t *types,uint32_t walkerType,int32_t buildingId)
{ return ObeliskWalkerIsWorkingOnBorrowed(walkers,grid,types,sizeof(*types),walkerType,buildingId); }
