#include "military/LegionRequests.h"
#include "walker/WalkerMotionIds.h"

#include "core/PercentageAdjust.h"
#include "military/TransportBoats.h"
#include "walker/WalkerTypeIds.h"

#include <stddef.h>
#include "walker/WalkerStateIds.h"
#include "military/FormationIds.h"
#include "military/FormationRecord.h"

enum {
    TransportShipWalkerType = 77,
    WarshipWalkerType = 78
};

_Static_assert(sizeof(TroopRequestDefinition) == 0x7c,
    "native troop-request definition layout changed");

/* Complete zero-callee C translation of Pharaoh.exe 0x004B8460. */
__declspec(noinline) int32_t WalkerFindLegionTransportShip(
    LegionRequestContext *context, int32_t formationId)
{
    int32_t walkerId;
    *context->currentWalkerId = 1;
    for (walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        const WalkerRecord *walker = &context->walkers[walkerId];
        if (walker->state != WalkerStateUnused && walker->type ==
            TransportShipWalkerType &&
            walker->shipFormationId == formationId) {
            *context->currentWalkerId = walkerId;
            return walkerId;
        }
    }
    *context->currentWalkerId = WalkerRecordCount;
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B8360. */
__declspec(noinline) int32_t FormationRequestStrength(
    const LegionRequestContext *context, int32_t requestId,
    int32_t *warshipStrength, int32_t *legionStrength)
{
    int32_t formationId;
    int32_t walkerId;
    int32_t legionTotal = 0;
    int32_t total;

    if (requestId < 0) return 0;
    for (formationId = 1; (size_t)formationId < context->formationCount;
         ++formationId) {
        const FormationRecord *formation =
            &context->formations[formationId];
        if (formation->state == FormationStateInUse && formation->isLegion != 0 &&
            formation->empireService != 0 && formation->memberCount != 0 &&
            formation->requestEventId == requestId) {
            int32_t base = formation->walkerType == Charioteer ? 200 : 100;
            legionTotal += (base + formation->strength) *
                formation->memberCount / 100;
        }
    }
    if (legionStrength != NULL) *legionStrength = legionTotal;

    total = legionTotal;
    for (walkerId = 1; (size_t)walkerId < context->walkerCount;
         ++walkerId) {
        const WalkerRecord *walker = &context->walkers[walkerId];
        if (walker->state != WalkerStateUnused && walker->type ==
            WarshipWalkerType &&
            walker->owner == context->currentPlayer &&
            walker->requestEventId == requestId) {
            total += WarshipStrength(context->walkers, walkerId);
        }
    }
    if (warshipStrength != NULL) *warshipStrength = total - legionTotal;
    return total;
}

/* Complete four-callee C translation of Pharaoh.exe 0x004B8890. */
__declspec(noinline) void FormationRequestLosses(LegionRequestContext *context,
    int32_t percentage, int32_t requestId)
{
    int32_t warshipStrength;
    int32_t formationId;
    int32_t walkerId;

    FormationRequestStrength(context, requestId,
        &warshipStrength, NULL);
    for (formationId = 1; (size_t)formationId < context->formationCount;
         ++formationId) {
        FormationRecord *formation = &context->formations[formationId];
        int32_t active = 0;
        int32_t casualties;
        int32_t member;
        if (formation->state != FormationStateInUse || formation->isLegion == 0 ||
            formation->requestEventId != requestId) continue;
        for (member = 0; member < formation->memberCount; ++member) {
            walkerId = formation->memberIds[member];
            if (walkerId > 0 && context->walkers[walkerId].state == WalkerStateAlive &&
                context->walkers[walkerId].actionState != WalkerActionDying) ++active;
        }
        casualties = AdjustByPercentage(active, percentage);
        if (active <= casualties) {
            if (FormationLegionIsOnShip(formation->memberIds, context->walkers)) {
                walkerId = WalkerFindLegionTransportShip(
                    context, formationId);
                if (walkerId != 0) {
                    context->walkers[walkerId].hitPoints = 0;
                    context->walkers[walkerId].state = 4;
                    context->walkers[walkerId].requestEventId = -1;
                }
            }
            formation->isAtFort = 1;
            formation->requestEventId = -1;
        }
        for (member = 0; member < formation->memberCount; ++member) {
            walkerId = formation->memberIds[member];
            if (walkerId > 0 && context->walkers[walkerId].state == WalkerStateAlive &&
                context->walkers[walkerId].actionState != WalkerActionDying &&
                casualties != 0) {
                --casualties;
                context->walkers[walkerId].state = WalkerStateDead;
            }
        }
    }

    warshipStrength = AdjustByPercentage(
        warshipStrength * 10, percentage);
    *context->currentWalkerId = 1;
    for (walkerId = 1; (size_t)walkerId < context->walkerCount;
         ++walkerId) {
        WalkerRecord *walker = &context->walkers[walkerId];
        int32_t strength;
        *context->currentWalkerId = walkerId;
        if (walker->state == WalkerStateUnused || walker->type !=
            WarshipWalkerType ||
            walker->owner != context->currentPlayer ||
            walker->requestEventId != requestId) continue;
        strength = walker->hitPoints;
        if (warshipStrength <= strength && percentage != 100) {
            walker->hitPoints -= warshipStrength;
            return;
        }
        walker->hitPoints = 0;
        walker->state = 4;
        warshipStrength -= strength;
        walker->requestEventId = -1;
    }
    *context->currentWalkerId = (int32_t)context->walkerCount;
}

/* Complete two-callee C translation of Pharaoh.exe 0x00446260. */
int32_t ScenarioTroopsRequestDispatched(
    LegionRequestContext *context, int32_t requestId)
{
    int32_t required = 1;
    int32_t strength;
    PercentageScaleResult scaled;

    if (requestId >= 0 && requestId < context->requestDefinitionCount)
        required = context->requestDefinitions[requestId].requiredStrength;
    strength = FormationRequestStrength(context, requestId,
        NULL, NULL);
    if (strength < required && *context->forceRequestResolution == 0) {
        FormationRequestLosses(context, 100, requestId);
        return 0;
    }
    if (*context->forceRequestResolution != 0) {
        *context->forceRequestResolution = 0;
        FormationRequestLosses(context, 0, requestId);
        return 1;
    }

    /* A zero strength faults in the native division; no losses follow. */
    scaled = ScaleValueToPercent(strength - required, strength);
    if (scaled.status != PercentageScaleValue)
        return 1;
    if (scaled.value < 10) required = 70;
    else if (scaled.value < 25) required = 50;
    else if (scaled.value < 50) required = 25;
    else if (scaled.value < 75) required = 15;
    else if (scaled.value < 100) required = 10;
    else required = scaled.value > 149 ? 0 : 5;
    FormationRequestLosses(context, required, requestId);
    return 1;
}
