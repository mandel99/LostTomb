#include "pharaoh/military/legion_requests.h"
#include "pharaoh/walker/walker_motion_ids.h"

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/military/transport_boats.h"
#include "pharaoh/walker/walker_type_ids.h"

#include <stddef.h>
#include "pharaoh/walker/walker_state_ids.h"
#include "pharaoh/military/formation_ids.h"

enum {
    PHARAOH_TRANSPORT_SHIP_WALKER_TYPE = 77,
    PHARAOH_WARSHIP_WALKER_TYPE = 78
};

_Static_assert(sizeof(PharaohTroopRequestDefinition) == 0x7c,
    "native troop-request definition layout changed");

/* Complete zero-callee C translation of Pharaoh.exe 0x004B8460. */
__declspec(noinline) int32_t pharaoh_walker_find_legion_transport_ship(
    PharaohLegionRequestContext *context, int32_t formation_id)
{
    int32_t walker_id;
    *context->current_walker_id = 1;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT;
         ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
        if (walker->state != WalkerStateUnused && walker->type ==
            PHARAOH_TRANSPORT_SHIP_WALKER_TYPE &&
            walker->ship_formation_id_092 == formation_id) {
            *context->current_walker_id = walker_id;
            return walker_id;
        }
    }
    *context->current_walker_id = PHARAOH_WALKER_RECORD_COUNT;
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B8360. */
__declspec(noinline) int32_t pharaoh_formation_request_strength(
    const PharaohLegionRequestContext *context, int32_t request_id,
    int32_t *warship_strength, int32_t *legion_strength)
{
    int32_t formation_id;
    int32_t walker_id;
    int32_t legion_total = 0;
    int32_t total;

    if (request_id < 0) return 0;
    for (formation_id = 1; (size_t)formation_id < context->formation_count;
         ++formation_id) {
        const PharaohNativeLegionRecord *formation =
            &context->formations[formation_id];
        if (formation->state == FormationStateInUse && formation->kind != 0 &&
            formation->empire_service != 0 && formation->member_count != 0 &&
            formation->deployment_status == request_id) {
            int32_t base = formation->strength_class == WalkerTypeCharioteer ? 200 : 100;
            legion_total += (base + formation->strength) *
                formation->member_count / 100;
        }
    }
    if (legion_strength != NULL) *legion_strength = legion_total;

    total = legion_total;
    for (walker_id = 1; (size_t)walker_id < context->walker_count;
         ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
        if (walker->state != WalkerStateUnused && walker->type ==
            PHARAOH_WARSHIP_WALKER_TYPE &&
            walker->owner == context->current_player &&
            walker->request_event_id == request_id) {
            total += pharaoh_warship_strength(context->walkers, walker_id);
        }
    }
    if (warship_strength != NULL) *warship_strength = total - legion_total;
    return total;
}

/* Complete four-callee C translation of Pharaoh.exe 0x004B8890. */
__declspec(noinline) void pharaoh_formation_request_losses(PharaohLegionRequestContext *context,
    int32_t percentage, int32_t request_id)
{
    int32_t warship_strength;
    int32_t formation_id;
    int32_t walker_id;

    pharaoh_formation_request_strength(context, request_id,
        &warship_strength, NULL);
    for (formation_id = 1; (size_t)formation_id < context->formation_count;
         ++formation_id) {
        PharaohNativeLegionRecord *formation = &context->formations[formation_id];
        int32_t active = 0;
        int32_t casualties;
        int32_t member;
        if (formation->state != FormationStateInUse || formation->kind == 0 ||
            formation->deployment_status != request_id) continue;
        for (member = 0; member < formation->member_count; ++member) {
            walker_id = formation->member_ids[member];
            if (walker_id > 0 && context->walkers[walker_id].state == WalkerStateAlive &&
                context->walkers[walker_id].action_state != WalkerActionDying) ++active;
        }
        casualties = pharaoh_adjust_by_percentage(active, percentage);
        if (active <= casualties) {
            if (pharaoh_formation_legion_is_on_ship(formation->member_ids, context->walkers)) {
                walker_id = pharaoh_walker_find_legion_transport_ship(
                    context, formation_id);
                if (walker_id != 0) {
                    context->walkers[walker_id].hit_points = 0;
                    context->walkers[walker_id].state = 4;
                    context->walkers[walker_id].request_event_id = -1;
                }
            }
            formation->deployment_blocked = 1;
            formation->deployment_status = -1;
        }
        for (member = 0; member < formation->member_count; ++member) {
            walker_id = formation->member_ids[member];
            if (walker_id > 0 && context->walkers[walker_id].state == WalkerStateAlive &&
                context->walkers[walker_id].action_state != WalkerActionDying &&
                casualties != 0) {
                --casualties;
                context->walkers[walker_id].state = 2;
            }
        }
    }

    warship_strength = pharaoh_adjust_by_percentage(
        warship_strength * 10, percentage);
    *context->current_walker_id = 1;
    for (walker_id = 1; (size_t)walker_id < context->walker_count;
         ++walker_id) {
        PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
        int32_t strength;
        *context->current_walker_id = walker_id;
        if (walker->state == WalkerStateUnused || walker->type !=
            PHARAOH_WARSHIP_WALKER_TYPE ||
            walker->owner != context->current_player ||
            walker->request_event_id != request_id) continue;
        strength = walker->hit_points;
        if (warship_strength <= strength && percentage != 100) {
            walker->hit_points -= warship_strength;
            return;
        }
        walker->hit_points = 0;
        walker->state = 4;
        warship_strength -= strength;
        walker->request_event_id = -1;
    }
    *context->current_walker_id = (int32_t)context->walker_count;
}

/* Complete two-callee C translation of Pharaoh.exe 0x00446260. */
int32_t pharaoh_scenario_troops_request_dispatched(
    PharaohLegionRequestContext *context, int32_t request_id)
{
    int32_t required = 1;
    int32_t strength;
    PharaohPercentageScaleResult scaled;

    if (request_id >= 0 && request_id < context->request_definition_count)
        required = context->request_definitions[request_id].required_strength;
    strength = pharaoh_formation_request_strength(context, request_id,
        NULL, NULL);
    if (strength < required && *context->force_request_resolution == 0) {
        pharaoh_formation_request_losses(context, 100, request_id);
        return 0;
    }
    if (*context->force_request_resolution != 0) {
        *context->force_request_resolution = 0;
        pharaoh_formation_request_losses(context, 0, request_id);
        return 1;
    }

    /* A zero strength faults in the native division; no losses follow. */
    scaled = pharaoh_scale_value_to_percent(strength - required, strength);
    if (scaled.status != PHARAOH_PERCENTAGE_SCALE_VALUE)
        return 1;
    if (scaled.value < 10) required = 70;
    else if (scaled.value < 25) required = 50;
    else if (scaled.value < 50) required = 25;
    else if (scaled.value < 75) required = 15;
    else if (scaled.value < 100) required = 10;
    else required = scaled.value > 149 ? 0 : 5;
    pharaoh_formation_request_losses(context, required, request_id);
    return 1;
}
