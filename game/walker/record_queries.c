#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/building/model_types.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/map/building_access_queries.h"
#include "pharaoh/walker/combat_steps.h"
#include "pharaoh/military/formation_ids.h"

#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

/* 0x00493610 */
void pharaoh_walker_update_service_roaming(
    const PharaohServiceRoamingContext *context)
{
    int32_t walker_id = *context->current_walker_id;
    PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
    const uint8_t action = walker->action_state;
    const int16_t home_building_id = walker->building_id;
    const uint32_t speed = (uint32_t)context->properties[walker->type].speed;

    if (action == WalkerActionFighting) {
        pharaoh_walker_melee_tick(context->melee, walker_id);
        return;
    }
    if (action == WalkerActionDying) {
        pharaoh_walker_wait_tick(context->walkers, walker_id);
        return;
    }
    if (action == ServiceRoamerActionRoaming) {
        walker->is_ghost = 0;
        walker->roam_length = (int16_t)((uint16_t)walker->roam_length + 1u);
        if (walker->roam_length >= walker->max_roam_length) {
            const PharaohBuildingTypeRecord *const home =
                &context->buildings[home_building_id];
            const uint32_t found = pharaoh_map_road_exists_within_distance(
                context->road_access, home->x, home->y, home->size, 2);
            walker_id = *context->current_walker_id;
            walker = &context->walkers[walker_id];
            if (found == 0) {
                walker->state = 2;
                context->operations->movement_update(
                    context->operations->user_data, walker_id, 1);
                return;
            }
            walker->action_state = ServiceRoamerActionReturning;
            walker->destination_x = (int16_t)*context->road_access->result_x;
            walker->destination_y = (int16_t)*context->road_access->result_y;
            pharaoh_walker_detach_slot_link(
                context->walkers, context->slot_walkers, walker_id);
            walker_id = *context->current_walker_id;
            context->walkers[walker_id].roam_length = 0;
        }
        context->operations->movement_update(
            context->operations->user_data, walker_id, 1);
        return;
    }
    if (action == ServiceRoamerActionReturning) {
        context->operations->move_ticks(
            context->operations->user_data, walker_id, speed);
        walker = &context->walkers[*context->current_walker_id];
        if (walker->direction == WalkerDirectionArrived || walker->direction == WalkerDirectionReroute ||
            walker->direction == WalkerDirectionLost) {
            walker->state = 2;
        }
        return;
    }
    walker->action_state = ServiceRoamerActionRoaming;
    walker->roam_length = walker->max_roam_length;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004ABD50. Native
 * globals and the 0x00493610 callback are explicit inputs. */
uint32_t pharaoh_walker_update_water_carrier(
    PharaohWalkerQueryRecord *walkers,
    const PharaohBuildingTypeRecord *buildings,
    const int32_t *current_walker_id,
    int32_t map_view_orientation,
    int32_t walking_image_base,
    int32_t corpse_image_base,
    const uint8_t *corpse_frame_offsets,
    int32_t *walker_image_direction,
    PharaohServiceRoamingUpdate update_service_roaming,
    void *user_data)
{
    int32_t walker_id = *current_walker_id;
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const PharaohBuildingTypeRecord *home;
    int32_t direction;

    walker->terrain_usage = 1;
    walker->use_cross_country = 0;
    walker->max_roam_length = 0x180;
    home = &buildings[walker->building_id];
    if (home->state != BuildingStateInUse || home->walker_id != walker_id)
        walker->state = 2;

    ++walker->animation_frame;
    if (walker->animation_frame >= 12)
        walker->animation_frame = 0;

    update_service_roaming(user_data, 1);
    walker_id = *current_walker_id;
    walker = &walkers[walker_id];
    direction = (int32_t)(int8_t)walker->direction - map_view_orientation;
    *walker_image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *walker_image_direction = direction;
    }

    if (walker->action_state == WalkerActionDying) {
        const int32_t frame = corpse_frame_offsets[walker->wait_ticks / 2];
        walker->image_id = corpse_image_base + frame;
        return (uint32_t)corpse_image_base;
    }
    walker->image_id = walking_image_base +
        (int32_t)walker->animation_frame * 8 + direction;
    return (uint32_t)direction;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0048E820. Native
 * candidate buffers and routing callback are explicit inputs. */
int32_t pharaoh_constable_find_closest_enemy(
    const PharaohWalkerQueryRecord *walkers,
    int32_t x, int32_t y, int32_t max_distance,
    int32_t *candidate_count, int32_t *search_best_distance,
    int32_t candidate_ids[100], int32_t candidate_offsets[100],
    int32_t *distance_x, int32_t *distance_y, /* 0x00D3B4FC/0x00D3B4F8 */
    PharaohConstableFindFirstTarget find_first_target,
    void *user_data)
{
    int32_t count = 0;

    *candidate_count = 0;
    *search_best_distance = 10000;
    for (int32_t id = 1; id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
        const PharaohWalkerQueryRecord *walker = &walkers[id];
        int32_t multiplier;
        int32_t dx;
        int32_t dy;
        int32_t distance;

        if (walker->state != WalkerStateAlive || walker->target_id_084 != 0)
            continue;
        if (count >= 100)
            break;
        if (walker->type == WalkerTypeIndigenousNative && walker->action_state == IndigenousNativeActionGoingToAlert) {
            multiplier = 1;
        } else if ((walker->type >= WalkerTypeEnemyArcher && walker->type <= WalkerTypeKingdomSoldier) ||
                   walker->type == WalkerTypeBedouinInfantry) {
            multiplier = 2;
        } else if (walker->type == WalkerTypeCrocodile || walker->type == WalkerTypeHyena ||
                   walker->type == WalkerTypeHippo || walker->type == WalkerTypeLion ||
                   walker->type == WalkerTypeScorpion || walker->type == WalkerTypeAsp ||
                   walker->type == WalkerTypeMummy) {
            multiplier = 3;
        } else {
            continue;
        }
        dx = x - walker->x;
        if (dx < 0) dx = -dx;
        *distance_x = dx;
        dy = y - walker->y;
        if (dy < 0) dy = -dy;
        *distance_y = dy;
        distance = (dx > dy ? dx : dy) * multiplier;
        if (distance < max_distance) {
            candidate_ids[count] = id;
            candidate_offsets[count] = walker->grid_offset;
            ++count;
        }
    }
    *candidate_count = count;
    if (count != 0) {
        const int32_t index = find_first_target(
            user_data, x, y, candidate_offsets, count);
        if (index > 0)
            return candidate_ids[index - 1];
    }
    return 0;
}

/* Complete two-callee C translation of Pharaoh.exe 0x0048E6F0. */
int32_t pharaoh_constable_try_engage_enemy(
    PharaohWalkerQueryRecord *walkers, int16_t *slot_walkers,
    int32_t walker_id, int32_t security_breach_duration,
    int32_t enemy_formation_count,
    int32_t *candidate_count, int32_t *search_best_distance,
    int32_t candidate_ids[100], int32_t candidate_offsets[100],
    int32_t *distance_x, int32_t *distance_y, /* 0x00D3B4FC/0x00D3B4F8 */
    PharaohConstableFindFirstTarget find_first_target,
    void *user_data)
{
    PharaohWalkerQueryRecord *const walker = &walkers[walker_id];
    uint8_t next_tick;
    int32_t enemy_id;

    if (security_breach_duration < 1 && enemy_formation_count < 1)
        return 0;
    switch (walker->action_state) {
    case WalkerActionDying:
    case WalkerActionFighting:
    case 8:
    case 9:
    case 12:
    case 13:
    case 14:
    case 15:
        return 0;
    default:
        break;
    }
    next_tick = (uint8_t)(walker->wait_ticks_next_target + 1u);
    walker->wait_ticks_next_target = next_tick;
    if (next_tick < 10) return 0;
    walker->wait_ticks_next_target = 0;
    enemy_id = pharaoh_constable_find_closest_enemy(
        walkers, walker->x, walker->y, 30,
        candidate_count, search_best_distance,
        candidate_ids, candidate_offsets, distance_x, distance_y,
        find_first_target, user_data);
    if (enemy_id < 1) return 0;
    walker->wait_ticks_next_target = 0;
    walker->action_state = LawWalkerActionChasing;
    walker->destination_x = walkers[enemy_id].x;
    walker->destination_y = walkers[enemy_id].y;
    walker->target_walker_id = (int16_t)enemy_id;
    walkers[enemy_id].target_id_084 = (int16_t)walker_id;
    walker->target_walker_created_sequence = walkers[enemy_id].created_sequence;
    pharaoh_walker_detach_slot_link(walkers, slot_walkers, walker_id);
    return 1;
}

_Static_assert(sizeof(PharaohWalkerQueryRecord) == PHARAOH_WALKER_RECORD_SIZE &&
    offsetof(PharaohWalkerQueryRecord, animation_frame) == 0x01 &&
    offsetof(PharaohWalkerQueryRecord, image_id) == 0x04 &&
    offsetof(PharaohWalkerQueryRecord, next_walker_id_on_same_tile) == 0x08 &&
    offsetof(PharaohWalkerQueryRecord, type) == 0x0a &&
    offsetof(PharaohWalkerQueryRecord, use_cross_country) == 0x0c &&
    offsetof(PharaohWalkerQueryRecord, state) == 0x0e &&
    offsetof(PharaohWalkerQueryRecord, owner) == 0x0f &&
    offsetof(PharaohWalkerQueryRecord, x) == 0x14 &&
    offsetof(PharaohWalkerQueryRecord, y) == 0x16 &&
    offsetof(PharaohWalkerQueryRecord, damage) == 0x1d &&
    offsetof(PharaohWalkerQueryRecord, grid_offset) == 0x20 &&
    offsetof(PharaohWalkerQueryRecord, destination_grid_offset) == 0x28 &&
    offsetof(PharaohWalkerQueryRecord, destination_x) == 0x24 &&
    offsetof(PharaohWalkerQueryRecord, destination_y) == 0x26 &&
    offsetof(PharaohWalkerQueryRecord, ship_landing_x) == 0x30 &&
    offsetof(PharaohWalkerQueryRecord, ship_landing_y) == 0x32 &&
    offsetof(PharaohWalkerQueryRecord, roam_length) == 0x44 &&
    offsetof(PharaohWalkerQueryRecord, monument_from_building) == 0x4a &&
    offsetof(PharaohWalkerQueryRecord, monument_travel_length) == 0x54 &&
    offsetof(PharaohWalkerQueryRecord, wait_ticks) == 0x36 &&
    offsetof(PharaohWalkerQueryRecord, action_state) == 0x38 &&
    offsetof(PharaohWalkerQueryRecord, counting_action_00b) == 0x0b &&
    offsetof(PharaohWalkerQueryRecord, slot_link_id) == 0x3a &&
    offsetof(PharaohWalkerQueryRecord, route_progress) == 0x3c &&
    offsetof(PharaohWalkerQueryRecord, route_length) == 0x3e &&
    offsetof(PharaohWalkerQueryRecord, max_roam_length) == 0x42 &&
    offsetof(PharaohWalkerQueryRecord, building_id) == 0x5a &&
    offsetof(PharaohWalkerQueryRecord, related_building_id_5c) == 0x5c &&
    offsetof(PharaohWalkerQueryRecord, entertainment_building_id) == 0x5e &&
    offsetof(PharaohWalkerQueryRecord, destination_payload_074) == 0x74 &&
    offsetof(PharaohWalkerQueryRecord, herd_target_id_60) == 0x60 &&
    offsetof(PharaohWalkerQueryRecord, is_ghost) == 0x65 &&
    offsetof(PharaohWalkerQueryRecord, leading_walker_id) == 0x68 &&
    offsetof(PharaohWalkerQueryRecord, name_id) == 0x70 &&
    offsetof(PharaohWalkerQueryRecord, terrain_usage) == 0x72 &&
    offsetof(PharaohWalkerQueryRecord, dock_wait_ticks) == 0x7b &&
    offsetof(PharaohWalkerQueryRecord, trader_record_id) == 0x7f &&
    offsetof(PharaohWalkerQueryRecord, wait_ticks_next_target) == 0x80 &&
    offsetof(PharaohWalkerQueryRecord, target_walker_id) == 0x82 &&
    offsetof(PharaohWalkerQueryRecord, target_id_084) == 0x84 &&
    offsetof(PharaohWalkerQueryRecord, created_sequence) == 0x86 &&
    offsetof(PharaohWalkerQueryRecord, target_walker_created_sequence) == 0x88 &&
    offsetof(PharaohWalkerQueryRecord, combat_flag_08b) == 0x8b &&
    offsetof(PharaohWalkerQueryRecord, combat_value_08c) == 0x8c &&
    offsetof(PharaohWalkerQueryRecord, combat_value_08e) == 0x8e &&
    offsetof(PharaohWalkerQueryRecord, combat_value_090) == 0x90 &&
    offsetof(PharaohWalkerQueryRecord, name_group) == 0x98 &&
    offsetof(PharaohWalkerQueryRecord, carried_goods) == 0x9c &&
    offsetof(PharaohWalkerQueryRecord, buyer_amounts) == 0xbc &&
    offsetof(PharaohWalkerQueryRecord, formation_id) == 0x11c &&
    offsetof(PharaohWalkerQueryRecord, monument_action_120) == 0x120 &&
    offsetof(PharaohWalkerQueryRecord, transport_state_124) == 0x124 &&
    offsetof(PharaohWalkerQueryRecord, hit_points) == 0x128 &&
    offsetof(PharaohWalkerQueryRecord, maximum_hit_points) == 0x12c &&
    offsetof(PharaohWalkerQueryRecord, transport_state_130) == 0x130 &&
    offsetof(PharaohWalkerQueryRecord, movement_speed) == 0x13c &&
    offsetof(PharaohWalkerQueryRecord, saved_source_x) == 0x14c &&
    offsetof(PharaohWalkerQueryRecord, saved_source_y) == 0x14e &&
    offsetof(PharaohWalkerQueryRecord, transport_state_154) == 0x154,
    "native walker query record layout");
_Static_assert(offsetof(PharaohWalkerQueryRecord, cart_image_id) == 0x180,
    "native walker cart image field offset");
_Static_assert(sizeof(PharaohWalkerMovementRecord) == PHARAOH_WALKER_RECORD_SIZE &&
    offsetof(PharaohWalkerMovementRecord, direction) == 9 &&
    offsetof(PharaohWalkerMovementRecord, movement_tick) == 0x31 &&
    offsetof(PharaohWalkerMovementRecord, movement_x) == 0x42 &&
    offsetof(PharaohWalkerMovementRecord, movement_y) == 0x44 &&
    offsetof(PharaohWalkerMovementRecord, ghost_visible) == 0x5d &&
    offsetof(PharaohWalkerMovementRecord, height_adjusted_ticks) == 0x6f &&
    offsetof(PharaohWalkerMovementRecord, height_current) == 0x70 &&
    offsetof(PharaohWalkerMovementRecord, height_target) == 0x71,
    "native walker movement overlay layout");
_Static_assert(sizeof(PharaohWalkerTypeProperties) == 0x38 &&
    offsetof(PharaohWalkerTypeProperties, maximum_damage) == 4 &&
    offsetof(PharaohWalkerTypeProperties, speed) == 0x20,
    "native walker-properties layout");

/* Complete zero-callee C translation of Pharaoh.exe 0x004B43A0. Native
 * field semantics remain unresolved, so the verified offsets are retained. */
void pharaoh_walker_step_field_4c_toward_50(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    if (walker->monument_from_position < walker->monument_to_position)
        ++walker->monument_from_position;
    else if (walker->monument_from_position > walker->monument_to_position)
        --walker->monument_from_position;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B43E0. */
void pharaoh_walker_step_field_4a_toward_4e(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    if (walker->monument_from_building < walker->monument_to_building)
        ++walker->monument_from_building;
    else if (walker->monument_from_building > walker->monument_to_building)
        --walker->monument_from_building;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B3F00. */
void pharaoh_walker_movement_advance_tick(
    PharaohWalkerMovementRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int32_t walker_id)
{
    PharaohWalkerMovementRecord *walker = &walkers[walker_id];
    switch ((int8_t)walker->direction) {
        case 0:
            walker->movement_y = (int16_t)((uint16_t)walker->movement_y - 1u);
            break;
        case 1:
            walker->movement_y = (int16_t)((uint16_t)walker->movement_y - 1u);
            walker->movement_x = (int16_t)((uint16_t)walker->movement_x + 1u);
            break;
        case 2:
            walker->movement_x = (int16_t)((uint16_t)walker->movement_x + 1u);
            break;
        case 3:
            walker->movement_y = (int16_t)((uint16_t)walker->movement_y + 1u);
            walker->movement_x = (int16_t)((uint16_t)walker->movement_x + 1u);
            break;
        case 4:
            walker->movement_y = (int16_t)((uint16_t)walker->movement_y + 1u);
            break;
        case 5:
            walker->movement_y = (int16_t)((uint16_t)walker->movement_y + 1u);
            walker->movement_x = (int16_t)((uint16_t)walker->movement_x - 1u);
            break;
        case 6:
            walker->movement_x = (int16_t)((uint16_t)walker->movement_x - 1u);
            break;
        case 7:
            walker->movement_y = (int16_t)((uint16_t)walker->movement_y - 1u);
            walker->movement_x = (int16_t)((uint16_t)walker->movement_x - 1u);
            break;
        default: break;
    }
    if (walker->height_adjusted_ticks != 0u) {
        --walker->height_adjusted_ticks;
        if (walker->height_adjusted_ticks == 0u) {
            walker->ghost_visible = 0;
            return;
        }
        walker->ghost_visible = 1;
        if (walker->height_current < walker->height_target)
            ++walker->height_current;
        if (walker->height_current > walker->height_target)
            --walker->height_current;
    } else if (walker->height_current != 0u) {
        --walker->height_current;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B28A0. */
void pharaoh_tower_sentry_movement_ticks(
    PharaohWalkerMovementRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int32_t walker_id, int32_t ticks)
{
    PharaohWalkerMovementRecord *walker = &walkers[walker_id];
    while (ticks > 0) {
        const uint8_t next = (uint8_t)(walker->movement_tick + 1u);
        walker->movement_tick = next;
        if ((int8_t)next < 15)
            pharaoh_walker_movement_advance_tick(walkers, walker_id);
        else
            walker->movement_tick = 15;
        --ticks;
    }
}
_Static_assert(offsetof(PharaohBuildingTypeRecord, dock_walker_ids) == 0xae,
    "native dock walker slots layout");
_Static_assert(sizeof(PharaohFormationTotalsRecord) == 0x90 &&
    offsetof(PharaohFormationTotalsRecord, kind) == 4 &&
    offsetof(PharaohFormationTotalsRecord, member_ids) == 8 &&
    offsetof(PharaohFormationTotalsRecord, movement_mode) == 0x2a &&
    offsetof(PharaohFormationTotalsRecord, anchor_x) == 0x2e &&
    offsetof(PharaohFormationTotalsRecord, coordinate_x_36) == 0x36 &&
    offsetof(PharaohFormationTotalsRecord, assignment_cursor) == 0x42 &&
    offsetof(PharaohFormationTotalsRecord, field_5e) == 0x5e &&
    offsetof(PharaohFormationTotalsRecord, enemy_type) == 0x6a &&
    offsetof(PharaohFormationTotalsRecord, direction) == 0x6b &&
    offsetof(PharaohFormationTotalsRecord, previous_x) == 0x6c &&
    offsetof(PharaohFormationTotalsRecord, direction_delay) == 0x70,
    "native formation totals layout");

/* Complete logical-byte C translation of Pharaoh.exe 0x00489970. */
uint8_t pharaoh_walker_route_get_first_available(
    PharaohWalkerQueryRecord *walkers, int32_t walker_id,
    int16_t route_owners[1000], int32_t *route_slot)
{
    int32_t owner;
    int32_t slot = walkers[walker_id].slot_link_id;
    if (slot != 0) {
        owner = route_owners[slot];
        if (owner == walker_id) {
            *route_slot = slot;
            slot = walkers[walker_id].slot_link_id;
            walkers[walker_id].slot_link_id = 0;
            route_owners[slot] = 0;
            return 1;
        }
        walkers[walker_id].slot_link_id = 0;
    }
    *route_slot = 1;
    for (;;) {
        slot = *route_slot;
        owner = route_owners[slot];
        if (owner == 0) return 1;
        if (owner < 0 || owner >= PHARAOH_WALKER_RECORD_COUNT) {
            route_owners[*route_slot] = 0;
            return 1;
        }
        if (walkers[owner].slot_link_id != slot) {
            route_owners[*route_slot] = 0;
            return 1;
        }
        if (walkers[owner].state != WalkerStateAlive) {
            walkers[owner].slot_link_id = 0;
            route_owners[*route_slot] = 0;
            return 1;
        }
        *route_slot = slot + 1;
        if (*route_slot >= 1000) {
            *route_slot = 0;
            return 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004B77D0. */
void pharaoh_formation_calculate_legion_totals(
    PharaohFormationTotalsRecord formations[50],
    const PharaohWalkerQueryRecord *walkers, int32_t *legion_count,
    int32_t *last_legion_id, int32_t *kind13_count)
{
    int32_t formation_id;
    *legion_count = 0;
    *last_legion_id = 0;
    *kind13_count = 0;
    for (formation_id = 1; formation_id < 50; ++formation_id) {
        PharaohFormationTotalsRecord *formation = &formations[formation_id];
        int32_t member;
        if (formation->state != FormationStateInUse || formation->assignment_cursor == 0u)
            continue;
        ++*legion_count;
        *last_legion_id = formation_id;
        if (formation->kind == WalkerTypeCharioteer) ++*kind13_count;
        if (formation->field_5e > 0) continue;
        for (member = 0; member < 16; ++member) {
            const int32_t walker_id = formation->member_ids[member];
            const PharaohWalkerQueryRecord *walker;
            if (walker_id == 0) break;
            walker = &walkers[walker_id];
            if (walker->state == WalkerStateAlive && walker->action_state != WalkerActionOnFerry &&
                walker->action_state != WalkerActionWaitingForFerry &&
                walker->action_state != SoldierActionJoiningLegion &&
                walker->action_state != SoldierActionJoiningFromAcademy) {
                formation->anchor_x = walker->x;
                formation->anchor_y = walker->y;
                break;
            }
        }
    }
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004B6FF0. */
int32_t pharaoh_formation_allocate_group(
    PharaohFormationTotalsRecord formations[50], uint16_t kind,
    int32_t mode, int32_t orientation, uint16_t x, uint16_t y)
{
    int32_t formation_id;
    for (formation_id = 10; formation_id < 50; ++formation_id) {
        PharaohFormationTotalsRecord *formation = &formations[formation_id];
        if (formation->state != FormationStateUnused) continue;
        if (formation->reserved_slot_69 != 0) {
            formation->state = 1;
            continue;
        }
        formation->coordinate_x_36 = (int16_t)x;
        formation->coordinate_y_38 = (int16_t)y;
        formation->state = 1;
        formation->assignment_cursor = 0;
        formation->reserved_01 = 0;
        formation->kind = (int16_t)kind;
        formation->legion_id = (uint8_t)(formation_id - 10);
        if (mode == FormationLayoutEnemyDoubleLine)
            mode = (orientation == 0 || orientation == 4) ? FormationLayoutTightLine : FormationLayoutTightLineTurned;
        formation->movement_mode = (int16_t)mode;
        formation->field_2c = 100;
        return formation_id;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B8130. */
void pharaoh_formation_update_directions(
    PharaohFormationTotalsRecord formations[50],
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT])
{
    int32_t formation_id;
    /* Formation 0 is never in use; the native starts at formation 1. */
    for (formation_id = 1; formation_id < 50; ++formation_id) {
        PharaohFormationTotalsRecord *formation = &formations[formation_id];
        int32_t dx, dy;
        if (formation->state != FormationStateInUse || formation->reserved_slot_69 != 0)
            continue;
        dx = formation->anchor_x < formation->previous_x
            ? formation->previous_x - formation->anchor_x
            : formation->anchor_x - formation->previous_x;
        dy = formation->anchor_y < formation->previous_y
            ? formation->previous_y - formation->anchor_y
            : formation->anchor_y - formation->previous_y;
        if (formation->direction_delay != 0) {
            --formation->direction_delay;
        } else if (formation->field_5c != 0) {
            formation->direction = walkers[formation->member_ids[0]].direction;
        } else {
            const int16_t mode = formation->movement_mode;
            if (mode != FormationLayoutMopUp && mode != FormationLayoutAtRest && mode != FormationLayoutMob && mode != 9 && mode != 12) {
                if (mode == 1 || mode == 3) {
                    if (formation->anchor_y < formation->previous_y)
                        formation->direction = 0;
                    else if (formation->previous_y < formation->anchor_y)
                        formation->direction = 4;
                } else if (mode == FormationLayoutTightLineTurned || mode == FormationLayoutLooseLineTurned) {
                    if (formation->anchor_x < formation->previous_x)
                        formation->direction = 6;
                    else if (formation->previous_x < formation->anchor_x)
                        formation->direction = 2;
                } else if (mode == FormationLayoutColumn || mode == 5) {
                    if (dy < dx) {
                        if (formation->anchor_x < formation->previous_x)
                            formation->direction = 6;
                        else if (formation->previous_x < formation->anchor_x)
                            formation->direction = 2;
                    } else {
                        if (formation->anchor_y < formation->previous_y)
                            formation->direction = 0;
                        else if (formation->previous_y < formation->anchor_y)
                            formation->direction = 4;
                    }
                }
            }
        }
        formation->previous_x = formation->anchor_x;
        formation->previous_y = formation->anchor_y;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004F1CB0. */
void pharaoh_monument_worker_reset_travel(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    const int16_t *building_id_grid, int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const int16_t building_id =
        building_id_grid[walker->destination_grid_offset];
    walker->monument_action_120 = 1;
    walker->monument_from_building = building_id;
    walker->monument_from_position = 0;
    walker->monument_to_building = building_id;
    walker->monument_to_position = 0;
    walker->monument_travel_progress = 1;
    walker->monument_travel_length = 15;
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x004F2BA0. */
uint8_t pharaoh_monument_worker_route_has_gap(
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const int16_t *building_id_grid, int32_t walker_id,
    uint32_t pyramid_style, const int32_t *regular_part_counts,
    const int32_t *style_five_part_counts)
{
    const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    int32_t building_id;
    int32_t root;
    int32_t part_count;
    int32_t remaining;
    int32_t part_id;
    if (walker->slot_link_id <= 0) return 1;
    building_id = building_id_grid[walker->destination_grid_offset];
    if (building_id == 0 || buildings[building_id].building_type != BuildingPyramid)
        return 1;
    remaining = walker->route_length - walker->route_progress;
    root = building_id - buildings[building_id].subtype;
    part_count = pyramid_style == 5u ?
        style_five_part_counts[buildings[root].pyramid_size_variant] :
        regular_part_counts[buildings[root].pyramid_size_variant];
    for (part_id = root; part_id < root + part_count; ++part_id) {
        const int32_t owner = buildings[part_id].pyramid_worker_id_64;
        const PharaohWalkerQueryRecord *other = &walkers[owner];
        int32_t linked_id;
        int32_t delta;
        if (!((other->type == WalkerTypeStoneMason && other->action_state == StonemasonActionWaiting) ||
              (other->type == WalkerTypeBricklayer && other->action_state == BricklayerActionWaiting)))
            continue;
        linked_id = other->leading_walker_id;
        if (linked_id == 0) continue;
        other = &walkers[linked_id];
        if (other->type != WalkerTypeLaborer || other->action_state != LaborerActionHaulingToPyramid ||
            other->slot_link_id <= 0) continue;
        delta = (other->route_length - other->route_progress) - remaining;
        if (delta < 0) delta = -delta;
        if (delta < 7) return 0;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00492360. */
int32_t pharaoh_caravan_leader_of_donkey(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    int32_t leader_id = walkers[walker_id].leading_walker_id;
    if (walkers[leader_id].type == WalkerTypeTradeCaravan) return leader_id;
    if (walkers[leader_id].type == WalkerTypeCaravanDonkey)
        return walkers[leader_id].leading_walker_id;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00462140. */
int32_t pharaoh_walker_count_assigned_to_building(
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    uint32_t walker_type)
{
    int32_t count = 0;
    int32_t walker_id;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT; ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        if (walker->state == WalkerStateAlive && walker->type == walker_type &&
            walker->building_id == building_id) {
            ++count;
        }
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004B7920. */
void pharaoh_legion_decrease_walker_damage(
    PharaohWalkerQueryRecord *walkers)
{
    int32_t walker_id;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT; ++walker_id) {
        PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        if (walker->state == WalkerStateAlive && walker->type >= WalkerTypeArcher &&
            walker->type <= WalkerTypeCharioteer && walker->action_state == SoldierActionAtRest &&
            walker->damage != 0u) {
            --walker->damage;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA9A0. */
uint8_t WalkerTypeIsHerdAnimal(int32_t walker_type)
{
    /* Native 0x004EA9A0 returns AL: walker types 68..70 (birds to antelope). */
    return walker_type >= 0x44 && walker_type <= 0x46;
}

/* Complete C translation of Pharaoh.exe 0x004EAA10. */
int32_t pharaoh_herd_animals_count_active_for_building(
    const PharaohWalkerQueryRecord *walkers, int32_t building_id)
{
    int32_t id, count = 0;
    for (id = 1; id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
        const PharaohWalkerQueryRecord *walker = &walkers[id];
        if (walker->state != WalkerStateUnused &&
            WalkerTypeIsHerdAnimal(walker->type) != 0 &&
            walker->herd_target_id_60 == building_id &&
            walker->action_state != WalkerActionDying && walker->action_state != AnimalActionKilled) {
            ++count;
        }
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004EAA60. */
int32_t pharaoh_herd_animals_count_action_for_building(
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    uint32_t action_state)
{
    int32_t id, count = 0;
    for (id = 1; id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
        const PharaohWalkerQueryRecord *walker = &walkers[id];
        if (walker->state != WalkerStateUnused &&
            WalkerTypeIsHerdAnimal(walker->type) != 0 &&
            walker->herd_target_id_60 == building_id &&
            walker->action_state == action_state) {
            ++count;
        }
    }
    return count;
}

/* Complete logical-byte C translation of Pharaoh.exe 0x004A35E0. */
bool pharaoh_walker_is_queued_for_ferry(
    const PharaohWalkerQueryRecord *walkers,
    const PharaohFerryQueueRecord *ferry_queues, int32_t walker_id)
{
    int32_t queue_id;

    if (walkers[walker_id].action_state != WalkerActionWaitingForFerry) return true;
    for (queue_id = 0; queue_id < PHARAOH_FERRY_QUEUE_COUNT; ++queue_id) {
        const PharaohFerryQueueRecord *record = &ferry_queues[queue_id];
        if (record->queue.state != 0 &&
            pharaoh_ring_queue_contains(&record->queue, walker_id)) {
            return true;
        }
    }
    return false;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004941B0. */
uint32_t pharaoh_schoolchild_update(PharaohWalkerQueryRecord *walkers,
    int32_t walker_id, int32_t image_base)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const int16_t previous_ticks = walker->wait_ticks;
    walker->wait_ticks = (int16_t)((uint16_t)previous_ticks + 1u);
    if (previous_ticks > 21) walker->state = 2;
    walker->image_id = (int32_t)((uint32_t)image_base +
        (uint32_t)(int32_t)walker->wait_ticks + 1u);
    return (uint32_t)walker_id * PHARAOH_WALKER_RECORD_SIZE;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004947A0. */
uint32_t pharaoh_worker_update(PharaohWalkerQueryRecord *walkers,
    const PharaohBuildingTypeRecord *buildings, int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const PharaohBuildingTypeRecord *home = &buildings[walker->building_id];
    walker->terrain_usage = 1;
    walker->use_cross_country = 0;
    walker->max_roam_length = 0x180;
    if (home->state != BuildingStateInUse || home->walker_id != walker_id) walker->state = 2;
    return (uint32_t)walker_id * PHARAOH_WALKER_RECORD_SIZE;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004B3470. */
int32_t pharaoh_walker_route_find_ferry_on_path(
    const PharaohWalkerQueryRecord *walkers,
    const PharaohBuildingTypeRecord *buildings,
    const int16_t *building_id_grid, const uint8_t *route_paths,
    const int32_t *direction_deltas, int32_t walker_id,
    int32_t ferry_building_id)
{
    const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    int32_t route_position = walker->route_progress;
    int32_t tile = walker->grid_offset;
    const int32_t linked_building_id =
        buildings[ferry_building_id].linked_ferry_building_id;

    while (route_position < walker->route_length) {
        const int32_t tile_building_id = building_id_grid[tile];
        if (buildings[tile_building_id].building_type == BuildingFerryLanding &&
            tile_building_id == linked_building_id) {
            if (buildings[ferry_building_id].num_workers > 0 &&
                buildings[linked_building_id].num_workers > 0) return 1;
            return 0;
        }
        tile += direction_deltas[
            route_paths[walker->slot_link_id * 500 + route_position]];
        ++route_position;
    }
    return 2;
}

/* Complete C translation of Pharaoh.exe 0x004B63D0. */
int32_t pharaoh_walker_action_is_6_7_22_or_23(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    uint32_t action = walkers[walker_id].action_state;
    return action == 6u || action == 7u || action == 22u || action == 23u;
}

/* Complete C translation of Pharaoh.exe 0x004B8330. */
int32_t pharaoh_warship_strength(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    return walkers[walker_id].hit_points / 10;
}

/* Complete C translation of Pharaoh.exe 0x004BD250. */
void pharaoh_walker_set_state_dead(
    PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    walkers[walker_id].state = 2;
}

/* Complete C translation of Pharaoh.exe 0x0049B390. */
void pharaoh_figure_seagulls_action(
    PharaohWalkerQueryRecord *walkers, int32_t current_walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[current_walker_id];
    walker->terrain_usage = 0;
    walker->is_ghost = 1;
    walker->use_cross_country = 1;
}

/* Complete C translation of Pharaoh.exe 0x004620C0. */
void pharaoh_boat_init_transport(PharaohWalkerQueryRecord *walkers,
    int32_t walker_id, const PharaohWalkerTypeProperties *properties)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const PharaohWalkerTypeProperties *type = &properties[walker->type];
    walker->transport_state_124 = 0;
    walker->hit_points = type->maximum_damage;
    walker->maximum_hit_points = type->maximum_damage;
    walker->transport_state_130 = 0;
    walker->movement_speed = type->speed;
    walker->transport_state_154 = 0;
}

/* Complete C translation of Pharaoh.exe 0x004A5A20. */
int32_t pharaoh_warship_find_target_at(
    const PharaohWalkerQueryRecord *walkers, const int16_t *walker_id_grid,
    int32_t grid_offset, int32_t excluded_walker_id)
{
    int32_t walker_id = walker_id_grid[grid_offset];
    while (walker_id != 0) {
        if (walker_id != excluded_walker_id) {
            uint8_t type = walkers[walker_id].type;
            if (type == WalkerTypeEnemyTransport || type == WalkerTypeEnemyWarship ||
                type == WalkerTypeEgyptianWarship || type == WalkerTypeEgyptianTransport) {
                return walker_id;
            }
        }
        walker_id = walkers[walker_id].next_walker_id_on_same_tile;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004A5A80. */
int32_t pharaoh_warship_find_ram_target(
    const PharaohWalkerQueryRecord *walkers, const int16_t *walker_id_grid,
    int32_t grid_start, int32_t walker_id)
{
    /* The native switch adds one tile step of the 228-wide grid. */
    static const int32_t direction_deltas[8] = {
        -228, -227, 1, 229, 228, 227, -1, -229
    };
    const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const uint8_t direction = walker->direction;
    int32_t grid_offset;
    int32_t target_id;

    if (direction > 7u) {
        return 0;
    }
    grid_offset = grid_start + walker->x + walker->y * 228;
    target_id = pharaoh_warship_find_target_at(
        walkers, walker_id_grid, grid_offset, walker_id);
    if (target_id == 0) {
        target_id = pharaoh_warship_find_target_at(walkers, walker_id_grid,
            grid_offset + direction_deltas[direction], walker_id);
    }
    return target_id;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004B56D0. */
int32_t pharaoh_walker_find_combat_target_on_tile(
    const PharaohWalkerQueryRecord *walkers, const int16_t *walker_id_grid,
    int32_t walker_id)
{
    int32_t candidate_id = walker_id_grid[walkers[walker_id].grid_offset];
    while (candidate_id > 0) {
        const PharaohWalkerQueryRecord *candidate = &walkers[candidate_id];
        if (candidate->action_state != WalkerActionDying) {
            const uint8_t type = candidate->type;
            if ((type >= WalkerTypeEnemyArcher && type <= WalkerTypeKingdomSoldier) ||
                (type == WalkerTypeIndigenousNative && candidate->action_state == IndigenousNativeActionGoingToAlert) ||
                type == WalkerTypeCrocodile || type == WalkerTypeHyena || type == WalkerTypeScorpion ||
                type == WalkerTypeAsp || type == WalkerTypeLion || type == WalkerTypeHippo ||
                type == WalkerTypeMummy || type == WalkerTypeBedouinInfantry || type == WalkerTypeEgyptianWarship ||
                type == WalkerTypeEgyptianTransport || type == WalkerTypeEnemyWarship || type == WalkerTypeEnemyTransport)
                return candidate_id;
        }
        candidate_id = candidate->next_walker_id_on_same_tile;
    }
    return 0;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004B5770. */
int32_t pharaoh_walker_find_projectile_victim_on_tile(
    const PharaohWalkerQueryRecord *walkers, const int16_t *walker_id_grid,
    int32_t walker_id)
{
    int32_t candidate_id = walker_id_grid[walkers[walker_id].grid_offset];
    while (candidate_id > 0) {
        const PharaohWalkerQueryRecord *candidate = &walkers[candidate_id];
        const uint8_t type = candidate->type;
        if (candidate->action_state != WalkerActionDying && type != WalkerTypeNone && type != WalkerTypeExplosion &&
            type != WalkerTypeStandardBearer && type != WalkerTypeMapFlag && type != WalkerTypeFlotsam &&
            (type < WalkerTypeIndigenousNative || type > WalkerTypeFerryBoat) && type < WalkerTypeCarpenter)
            return candidate_id;
        candidate_id = candidate->next_walker_id_on_same_tile;
    }
    return 0;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004998F0. */
int32_t pharaoh_walker_find_nearest_unassigned_soldier(
    const PharaohWalkerQueryRecord *walkers, int32_t x, int32_t y,
    uint32_t *best_distance, uint32_t *distance_dx, uint32_t *distance_dy)
{
    int32_t walker_id, result = 0;
    *best_distance = 10000;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT;
         ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        uint32_t distance;
        const int32_t walker_x = walker->x;
        const int32_t walker_y = walker->y;
        if (walker->state != WalkerStateAlive || walker->action_state == WalkerActionDying ||
            walker->target_id_084 != 0 || walker->type < WalkerTypeArcher ||
            walker->type > WalkerTypeCharioteer) continue;
        *distance_dx = walker_x < x
            ? (uint32_t)x - (uint32_t)walker_x
            : (uint32_t)walker_x - (uint32_t)x;
        *distance_dy = walker_y < y
            ? (uint32_t)y - (uint32_t)walker_y
            : (uint32_t)walker_y - (uint32_t)y;
        distance = *distance_dy;
        if ((int32_t)*distance_dy <= (int32_t)*distance_dx)
            distance = *distance_dx;
        if ((int32_t)distance < (int32_t)*best_distance) {
            *best_distance = distance;
            result = walker_id;
        }
    }
    if (result == 0) {
        for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT;
             ++walker_id) {
            const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
            if (walker->state == WalkerStateAlive && walker->action_state != WalkerActionDying &&
                walker->type >= WalkerTypeArcher && walker->type <= WalkerTypeCharioteer)
                return walker_id;
        }
    }
    return result;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00496640.
 * The fixed loop is the native assertion behavior, not a polling loop. */
int32_t pharaoh_buyer_assert_no_predecessor(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    if (walkers[walker_id].leading_walker_id != 0) {
        for (;;) {
        }
    }
    return walker_id;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00495A40. */
int32_t pharaoh_trade_ship_can_leave_dock(
    PharaohWalkerQueryRecord *walkers,
    const PharaohBuildingTypeRecord *buildings, int32_t walker_id)
{
    PharaohWalkerQueryRecord *ship = &walkers[walker_id];
    const PharaohBuildingTypeRecord *dock =
        &buildings[ship->entertainment_building_id];
    int32_t slot;
    if (dock->state != BuildingStateInUse ||
        (dock->building_type != BuildingDock && dock->building_type != BuildingDockUp) ||
        dock->num_workers <= 0)
        return 1;
    for (slot = 0; slot < 3; ++slot) {
        const int32_t queued_id = dock->dock_walker_ids[slot];
        if (queued_id != 0 && walkers[queued_id].state == WalkerStateAlive &&
            walkers[queued_id].action_state != DockerActionIdle)
            return 0;
    }
    ++ship->dock_wait_ticks;
    if (ship->dock_wait_ticks < 10) return 0;
    ship->dock_wait_ticks = 11;
    return 1;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00495B60. */
int32_t pharaoh_trade_ship_dock_activity(
    const PharaohWalkerQueryRecord *walkers,
    const PharaohBuildingTypeRecord *buildings, int32_t walker_id)
{
    const PharaohWalkerQueryRecord *ship = &walkers[walker_id];
    const PharaohBuildingTypeRecord *dock =
        &buildings[ship->entertainment_building_id];

    if (dock->state != BuildingStateInUse ||
        (dock->building_type != BuildingDock && dock->building_type != BuildingDockUp)) {
        return 1;
    }
    for (int32_t slot = 0; slot < 3; ++slot) {
        const int32_t queued_id = dock->dock_walker_ids[slot];
        if (queued_id == 0 || walkers[queued_id].state != WalkerStateAlive) continue;
        switch (walkers[queued_id].action_state) {
            case 9: case 11: case 14: case 15:
                return 1;
            case 10: case 12: case 13: case 16:
                return 2;
            default:
                break;
        }
    }
    return 0;
}




/* Complete full-EAX C translation of Pharaoh.exe 0x004B5830. */
int32_t pharaoh_walker_enemy_near_building_site(
    const PharaohWalkerQueryRecord *walkers,
    int32_t first_x, int32_t first_y, int32_t second_x, int32_t second_y)
{
    int32_t walker_id;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT;
         ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        int32_t dx, dy;
        if (walker->state != WalkerStateAlive ||
            !((walker->type >= WalkerTypeEnemyArcher && walker->type <= WalkerTypeKingdomSoldier) ||
              walker->type == WalkerTypeBedouinInfantry)) continue;
        dx = walker->x < first_x ? first_x - walker->x : walker->x - first_x;
        dy = walker->y < first_y ? first_y - walker->y : walker->y - first_y;
        if (dx <= 12 && dy <= 12) return 1;
        dx = walker->x < second_x ? second_x - walker->x : walker->x - second_x;
        dy = walker->y < second_y ? second_y - walker->y : walker->y - second_y;
        if (dx <= 12 && dy <= 12) return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B7510. */
void pharaoh_walker_kill_tower_sentries_at(
    PharaohWalkerQueryRecord *walkers, int32_t x, int32_t y,
    uint32_t *distance_dx, uint32_t *distance_dy)
{
    int32_t walker_id;
    for (walker_id = 0; walker_id < PHARAOH_WALKER_RECORD_COUNT;
         ++walker_id) {
        PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        uint32_t distance;
        int32_t walker_x, walker_y;
        if (walker->state != WalkerStateAlive || walker->type != WalkerTypeSentry ||
            walker->action_state == WalkerActionDying) continue;
        walker_x = walker->x;
        walker_y = walker->y;
        if (x < walker_x) *distance_dx = (uint32_t)walker_x - (uint32_t)x;
        else if (walker_x < x) *distance_dx = (uint32_t)x - (uint32_t)walker_x;
        else *distance_dx = 0;
        if (y < walker_y) *distance_dy = (uint32_t)walker_y - (uint32_t)y;
        else if (walker_y < y) *distance_dy = (uint32_t)y - (uint32_t)walker_y;
        else *distance_dy = 0;
        distance = *distance_dy;
        if ((int32_t)*distance_dy <= (int32_t)*distance_dx)
            distance = *distance_dx;
        if ((int32_t)distance <= 1) walker->state = 2;
    }
}

/* Concrete borrowed type WORDs; the stride is2 for the old API or264 for
 * the actual building pool. Both adapters execute the same query bodies. */
/* The native indexes the pool with the sign-extended grid WORD (movsx). */
static int16_t monument_type_field(const int16_t *first,size_t stride,int32_t id)
{ return *(const int16_t *)((const uint8_t *)first+(ptrdiff_t)id*(ptrdiff_t)stride); }

/* Complete C translation of Pharaoh.exe 0x00420500. */
uint8_t pharaoh_sphinx_walker_is_working_on_borrowed(
    const PharaohWalkerQueryRecord *walkers, const int16_t *building_id_grid,
    const int16_t *building_types,size_t building_type_stride,uint32_t walker_type)
{
    int32_t walker_id;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT; ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        if (walker->state == WalkerStateAlive && walker->type == walker_type &&
            monument_type_field(building_types,building_type_stride,building_id_grid[
                walker->destination_grid_offset]) == 0xd2) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004E60F0. */
uint8_t pharaoh_obelisk_walker_is_working_on_borrowed(
    const PharaohWalkerQueryRecord *walkers, const int16_t *building_id_grid,
    const int16_t *building_types,size_t building_type_stride,uint32_t walker_type,
    int32_t building_id)
{
    int32_t walker_id;
    /* As 0x004E60F0: per matching walker, read its destination's building id,
       then test the obelisk's own type, then compare the ids. */
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT; ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        if (walker->state == WalkerStateAlive && walker->type == walker_type) {
            /* volatile: the native reads the grid before the type test. */
            const int32_t destination =
                *(const volatile int16_t *)&building_id_grid[walker->destination_grid_offset];
            const int16_t type = monument_type_field(building_types,
                building_type_stride, building_id);
            if ((type == BuildingSmallObelisk || type == BuildingLargeObelisk) && building_id == destination)
                return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B1D10. */
int32_t pharaoh_direction_is_same_or_adjacent(int32_t first, int32_t second)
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
int32_t pharaoh_walker_find_linked_type_77(
    const PharaohWalkerQueryRecord *walkers, const int16_t *heads,
    int32_t head_index)
{
    int32_t walker_id = heads[head_index];
    while (walker_id != 0) {
        if (walkers[walker_id].type == WalkerTypeTransport) return walker_id;
        walker_id = walkers[walker_id].next_walker_id_on_same_tile;
    }
    return 0;
}

int32_t pharaoh_walker_find_linked_type_78(
    const PharaohWalkerQueryRecord *walkers, const int16_t *heads,
    int32_t head_index)
{
    int32_t walker_id = heads[head_index];
    while (walker_id != 0) {
        if (walkers[walker_id].type == WalkerTypeWarship) return walker_id;
        walker_id = walkers[walker_id].next_walker_id_on_same_tile;
    }
    return 0;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00495D70. */
uint8_t pharaoh_walker_has_any_value_bc(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    int32_t index;
    for (index = 0; index < 4; ++index)
        if (walkers[walker_id].buyer_amounts[index] != 0) return 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B3250. */
void pharaoh_walker_detach_slot_link(
    PharaohWalkerQueryRecord *walkers, int16_t *slot_walkers,
    int32_t walker_id)
{
    const int16_t slot = walkers[walker_id].slot_link_id;
    if (slot > 0) {
        if (slot_walkers[slot] == walker_id) slot_walkers[slot] = 0;
        walkers[walker_id].slot_link_id = 0;
    }
}

/* Complete two-callee C translation of Pharaoh.exe 0x004AD350. */
void pharaoh_enemy_transport_wait(
    PharaohWalkerQueryRecord *walkers, int16_t *slot_walkers,
    int32_t walker_id, int32_t *moving, int16_t river_exit_x,
    int16_t river_exit_y,
    PharaohWaterFarthestOnLine water_farthest_on_line, void *user_data)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    int32_t x;
    int32_t y;
    walker->is_ghost = 0;
    *moving = 0;
    walker->wait_ticks = (int16_t)((uint16_t)walker->wait_ticks - 1u);
    if (walker->wait_ticks > 0) return;
    walker->wait_ticks = 0;
    walker->source_x = walker->x;
    walker->source_y = walker->y;
    if (walker->transport_state_130 != 0u) {
        (void)water_farthest_on_line(user_data, walker->x, walker->y,
            walker->ship_landing_x, walker->ship_landing_y, &x, &y);
        walker->destination_x = (int16_t)x;
        walker->destination_y = (int16_t)y;
        walker->action_state = InvaderTransportActionLanding;
        pharaoh_walker_detach_slot_link(walkers, slot_walkers, walker_id);
        return;
    }
    walker->destination_x = river_exit_x;
    walker->destination_y = river_exit_y;
    walker->action_state = InvaderTransportActionLeaving;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004AE1F0. */
void pharaoh_enemy_warship_wait(
    PharaohWalkerQueryRecord *walkers, int16_t *slot_walkers,
    int32_t walker_id, int16_t river_entry_x, int16_t river_entry_y)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    walker->wait_ticks = (int16_t)((uint16_t)walker->wait_ticks - 1u);
    if (walker->wait_ticks > 0) return;
    walker->wait_ticks = 0;
    walker->is_ghost = 0;
    walker->source_x = walker->x;
    walker->source_y = walker->y;
    walker->destination_x = river_entry_x;
    walker->destination_y = river_entry_y;
    walker->action_state = InvaderWarshipActionPatrolling;
    pharaoh_walker_detach_slot_link(walkers, slot_walkers, walker_id);
}

/* Complete two-callee C translation of Pharaoh.exe 0x004AE270. */
void pharaoh_enemy_warship_move(
    PharaohWalkerQueryRecord *walkers, int16_t *slot_walkers,
    int32_t walker_id, int32_t *moving,
    PharaohShipMove ship_move, void *user_data)
{
    PharaohWalkerQueryRecord *const walker = &walkers[walker_id];
    ship_move(user_data, walker_id, 0);
    *moving = 1;
    walker->is_ghost = 0;
    if (walker->direction == WalkerDirectionReroute || walker->direction == WalkerDirectionLost) {
        pharaoh_walker_detach_slot_link(walkers, slot_walkers, walker_id);
    }
}

/* Complete two-callee C translation of Pharaoh.exe 0x004AEC80. */
void pharaoh_enemy_warship_leave(
    PharaohWalkerQueryRecord *walkers, int16_t *slot_walkers,
    int32_t walker_id, int32_t current_walker_id, int32_t *moving,
    PharaohShipMove ship_move, void *user_data)
{
    PharaohWalkerQueryRecord *const current = &walkers[current_walker_id];
    ship_move(user_data, walker_id, 0);
    *moving = 1;
    if (current->direction == WalkerDirectionReroute) {
        pharaoh_walker_detach_slot_link(
            walkers, slot_walkers, current_walker_id);
        return;
    }
    if (current->direction == WalkerDirectionLost || current->direction == WalkerDirectionArrived) {
        current->state = 2;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A34B0. */
int32_t pharaoh_walker_formation_positive_count(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id,
    const PharaohFormationValueRow *formation_values)
{
    int32_t index, count = 0;
    const int32_t formation = walkers[walker_id].formation_id;
    for (index = 0; index < 4; ++index)
        if (formation_values[formation][index] > 0) ++count;
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004B1D50. */
void pharaoh_walker_wait_tick(
    PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    if (walker->wait_ticks < 0) walker->wait_ticks = 0;
    ++walker->wait_ticks;
    if (walker->wait_ticks > 0x7f) {
        walker->wait_ticks = 0x7f;
        walker->state = 2;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00492580. */
void pharaoh_protestor_action(PharaohWalkerQueryRecord *walkers,
    int32_t walker_id, const uint8_t *corpse_frame_offsets,
    int32_t corpse_image_base, int32_t protestor_image_base)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    walker->terrain_usage = 1;
    ++walker->animation_frame;
    if (walker->animation_frame >= 64u) walker->animation_frame = 0;
    walker->cart_image_id = 0;
    if (walker->action_state == WalkerActionDying)
        pharaoh_walker_wait_tick(walkers, walker_id);
    walker = &walkers[walker_id];
    walker->wait_ticks = (int16_t)((uint16_t)walker->wait_ticks + 1u);
    if (walker->wait_ticks > 200) {
        walker->state = 2;
        walker->animation_frame = 0;
    }
    if (walker->action_state == WalkerActionDying) {
        walker->image_id = corpse_image_base +
            corpse_frame_offsets[walker->wait_ticks / 2];
    } else {
        walker->image_id = protestor_image_base +
            (int32_t)walker->animation_frame * 8;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A34F0. */
int32_t pharaoh_walker_find_chain_type_55(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id,
    int32_t *depth)
{
    int32_t links = 0;
    int32_t linked_id = walkers[walker_id].leading_walker_id;
    *depth = 1;
    do {
        if (walkers[linked_id].type == WalkerTypeLaborer) return linked_id;
        ++links;
        ++*depth;
        linked_id = walkers[linked_id].leading_walker_id;
    } while (links < 8);
    return 0;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B54F0. */
int32_t pharaoh_walker_chain_count(
    const PharaohWalkerQueryRecord *walkers, const int16_t *walker_ids,
    int32_t grid_offset)
{
    int32_t count = 0;
    int32_t walker_id = walker_ids[grid_offset];
    while (walker_id != 0) {
        ++count;
        walker_id = walkers[walker_id].next_walker_id_on_same_tile;
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004BC620. */
int32_t pharaoh_walker_nth_active_player_type_78(
    const PharaohWalkerQueryRecord *walkers, int32_t ordinal,
    uint8_t current_player)
{
    int32_t id, found = 1;
    for (id = 1; id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
        if (walkers[id].state != WalkerStateUnused && walkers[id].type == WalkerTypeWarship &&
            walkers[id].owner == current_player) {
            if (found == ordinal) return id;
            ++found;
        }
    }
    return 0;
}




/* Complete C translation of Pharaoh.exe 0x004B8AA0. */
void pharaoh_walker_recount_player_naval_types(
    const PharaohWalkerQueryRecord *walkers, uint32_t current_player,
    uint8_t *type_77_count, uint8_t *type_78_count,
    uint8_t *flagged_type_78_count)
{
    int32_t walker_id;
    *flagged_type_78_count = 0;
    *type_78_count = 0;
    *type_77_count = 0;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT;
         ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        if (walker->state == WalkerStateUnused || walker->owner != current_player) continue;
        if (walker->type == WalkerTypeWarship) {
            ++*type_78_count;
            if (((const uint8_t *)walker)[2] != 0) ++*flagged_type_78_count;
        } else if (walker->type == WalkerTypeTransport) {
            ++*type_77_count;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004D3CC0. */
void pharaoh_walker_save_type_78_sources(PharaohWalkerQueryRecord *walkers)
{
    int32_t id;
    for (id = 1; id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
        PharaohWalkerQueryRecord *w = &walkers[id];
        if (w->type == WalkerTypeWarship && w->state == WalkerStateAlive && w->action_state != WalkerActionDying) {
            w->saved_source_x = w->x;
            w->saved_source_y = w->y;
        }
    }
}

/* Complete logical-byte translation of Pharaoh.exe 0x004EAAC0. */
uint8_t pharaoh_animal_is_amphibious_climate(
    uint8_t is_prey, uint8_t climate, int16_t predator_kind,
    const uint8_t *prey_table, const uint8_t *predator_table)
{
    if (is_prey != 0) return prey_table[(uint32_t)climate * 0x30u];
    return predator_table[
        ((int32_t)predator_kind + (int32_t)climate * 2) * 0x30];
}

/* Complete C translation of Pharaoh.exe 0x0043EEB0. */
int32_t pharaoh_minimap_walker_ship_kind(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    while (walker_id != 0) {
        const uint8_t type = walkers[walker_id].type;
        if (type == WalkerTypeWarship || type == WalkerTypeTransport || type == WalkerTypeFishingBoat ||
            type == WalkerTypeFerryBoat || type == WalkerTypeTradeShip) return 1;
        if (type == WalkerTypeEnemyWarship || type == WalkerTypeEnemyTransport || type == WalkerTypeEgyptianWarship || type == WalkerTypeEgyptianTransport) return 2;
        walker_id = walkers[walker_id].next_walker_id_on_same_tile;
    }
    return 0;
}

void pharaoh_walker_sink_all_ships(
    PharaohWalkerQueryRecord *walkers, PharaohBuildingTypeRecord *buildings)
{
    int32_t walker_id;
    for (walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT; ++walker_id) {
        PharaohWalkerQueryRecord *ship = &walkers[walker_id];
        if (ship->state == WalkerStateAlive &&
            (ship->type == WalkerTypeFishingBoat || ship->type == WalkerTypeTransport || ship->type == WalkerTypeWarship)) {
            const int32_t building_id = ship->building_id;
            ship->building_id = 0;
            ship->type = 67;
            ship->wait_ticks = 0;
            buildings[building_id].runtime_value_b4 = 0;
        }
    }
}

int32_t pharaoh_delivery_boy_find_buyer(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    int32_t depth;
    int32_t current = walkers[walker_id].leading_walker_id;
    for (depth = 0; depth < 8; ++depth) {
        if (walkers[current].type == WalkerTypeBazaarBuyer) return current;
        current = walkers[current].leading_walker_id;
    }
    return 0;
}

/* The native distance stores both axis deltas in the shared distance
   globals before it returns the larger one. */
static int32_t walker_chebyshev_distance(
    int32_t x1, int32_t y1, int32_t x2, int32_t y2,
    int32_t *distance_dx, int32_t *distance_dy)
{
    *distance_dx = x1 < x2 ? x2 - x1 : x1 - x2;
    *distance_dy = y1 < y2 ? y2 - y1 : y1 - y2;
    return *distance_dx < *distance_dy ? *distance_dy : *distance_dx;
}

int32_t pharaoh_warship_find_enemy_at(
    const PharaohWalkerQueryRecord *walkers,
    const PharaohWalkerTypeProperties *properties, int32_t current_walker_id,
    int32_t x, int32_t y, int32_t range,
    int32_t *result_x, int32_t *result_y, int32_t *best_distance,
    int32_t *distance_dx, int32_t *distance_dy)
{
    int32_t candidate_id;
    int32_t best_id = 0;
    int32_t best_score = 0;
    *best_distance = range;
    for (candidate_id = 1; candidate_id < PHARAOH_WALKER_RECORD_COUNT;
         ++candidate_id) {
        const PharaohWalkerQueryRecord *candidate = &walkers[candidate_id];
        int32_t distance;
        int32_t score;
        if (candidate->state != WalkerStateAlive || candidate->action_state == WalkerActionDying) continue;
        switch (candidate->type) {
            case WalkerTypeEnemyArcher: case WalkerTypeEnemyInfantry: case WalkerTypeEnemyChariot: case WalkerTypeEgyptianInfantry: case WalkerTypeEgyptianArcher: case WalkerTypeEgyptianChariot: case WalkerTypeBedouinInfantry:
                distance = walker_chebyshev_distance(x, y, candidate->x, candidate->y,
                    distance_dx, distance_dy);
                if (distance > properties[walkers[current_walker_id].type].missile_range)
                    continue;
                score = 17;
                break;
            case WalkerTypeEnemyTransport: case WalkerTypeEgyptianTransport:
                score = candidate->transport_state_130 != 0 ? 25 : 10;
                distance = walker_chebyshev_distance(x, y, candidate->x, candidate->y,
                    distance_dx, distance_dy);
                break;
            case WalkerTypeEnemyWarship: case WalkerTypeEgyptianWarship:
                distance = walker_chebyshev_distance(x, y, candidate->x, candidate->y,
                    distance_dx, distance_dy);
                score = 15;
                break;
            default:
                continue;
        }
        if (score - distance > best_score - *best_distance) {
            best_id = candidate_id;
            best_score = score;
            *best_distance = distance;
        }
    }
    if (best_id == 0) return 0;
    *result_y = walkers[best_id].y;
    *result_x = walkers[best_id].x;
    return best_id;
}

int32_t pharaoh_warship_find_enemy(
    const PharaohWalkerQueryRecord *walkers,
    const PharaohWalkerTypeProperties *properties, int32_t walker_id,
    int32_t range, int32_t *result_x, int32_t *result_y,
    int32_t *best_distance, int32_t *distance_dx, int32_t *distance_dy)
{
    return pharaoh_warship_find_enemy_at(walkers, properties, walker_id,
        (int32_t)walkers[walker_id].x, (int32_t)walkers[walker_id].y, range,
        result_x, result_y, best_distance, distance_dx, distance_dy);
}

/* Complete full-EAX leaf translation of Pharaoh.exe 0x0048B320. */
int32_t pharaoh_cart_resource_sprite_group(int32_t resource_kind)
{
    if (resource_kind >= 1 && resource_kind <= 26)
        return 0x74 + resource_kind;
    switch (resource_kind) {
        case 28: return 0x90;
        case 29: return 0x92;
        case 30: return 0x93;
        case 31: return 0x2a2;
        case 32: return 0x2a3;
        case 33: return 0x2a4;
        case 34: return 0x2a5;
        case 35: return 0x2a6;
        default: return 0x74;
    }
}

enum PharaohWalkerTextNameGroup {
    PHARAOH_NAME_CITIZEN = 254,
    PHARAOH_NAME_HOMELESS = 255,
    PHARAOH_NAME_LABORER = 256,
    PHARAOH_NAME_PATRICIAN = 257,
    PHARAOH_NAME_HUNTER = 258,
    PHARAOH_NAME_MARKET = 259,
    PHARAOH_NAME_DELIVERY_BOY = 260,
    PHARAOH_NAME_TRADE_SHIP = 261,
    PHARAOH_NAME_TRADE_CARAVAN = 262,
    PHARAOH_NAME_ENTERTAINER = 263,
    PHARAOH_NAME_MUSICIAN = 264,
    PHARAOH_NAME_DANCER = 265,
    PHARAOH_NAME_TEACHER = 271,
    PHARAOH_NAME_HEALTH_WORKER = 272,
    PHARAOH_NAME_EMBALMER = 273,
    PHARAOH_NAME_FIREMAN = 274,
    PHARAOH_NAME_ARCHITECT = 275,
    PHARAOH_NAME_CONSTABLE = 276,
    PHARAOH_NAME_TAX_COLLECTOR = 277,
    PHARAOH_NAME_MAGISTRATE = 278,
    PHARAOH_NAME_FERRY_BOAT = 279,
    PHARAOH_NAME_TOWER_SENTRY = 280,
    PHARAOH_NAME_ENEMY_TYPE_7 = 281,
    PHARAOH_NAME_ENEMY_TYPE_6 = 282,
    PHARAOH_NAME_ENEMY_TYPE_5 = 283,
    PHARAOH_NAME_ENEMY_TYPE_4 = 284,
    PHARAOH_NAME_ENEMY_TYPE_0 = 285,
    PHARAOH_NAME_ENEMY_TYPE_2 = 286,
    PHARAOH_NAME_ENEMY_TYPE_1 = 287,
    PHARAOH_NAME_ENEMY_TYPE_3 = 288,
    PHARAOH_NAME_ENEMY_SHIP = 289,
    PHARAOH_NAME_BEDOUIN = 290,
    PHARAOH_NAME_ENEMY_EXTRA_FIRST = 300,
    PHARAOH_NAME_ENEMY_EXTRA_LAST = 303
};

static int32_t *walker_name_counter(
    PharaohWalkerNameCounters *counters, int32_t group)
{
    if (group >= PHARAOH_NAME_ENEMY_EXTRA_FIRST)
        return &counters->by_slot[PHARAOH_NAME_ENEMY_EXTRA_LAST - group];
    return &counters->by_slot[294 - group];
}

static void walker_assign_name(PharaohWalkerQueryRecord *walker,
    PharaohWalkerNameCounters *counters, int32_t group, int32_t count)
{
    int32_t *counter = walker_name_counter(counters, group);
    walker->name_id = (int16_t)*counter;
    walker->name_group = group;
    ++*counter;
    if (*counter >= count) *counter = 0;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B5AF0. */
void pharaoh_walker_name_set(
    PharaohWalkerQueryRecord *walkers,
    const PharaohFormationTotalsRecord formations[50],
    PharaohWalkerNameCounters *counters, int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    switch (walker->type) {
        case WalkerTypeExplosion: case WalkerTypeStandardBearer: case WalkerTypeCreature: case WalkerTypeSeagulls: case WalkerTypeChariotRacer: case WalkerTypeFish: case WalkerTypeShowman:
            return;

        case WalkerTypeImmigrant: case WalkerTypeEmigrant: case WalkerTypeDeliveryMan: case WalkerTypeCitizen: case WalkerTypeWarehouseman: case WalkerTypeWorker: case WalkerTypeDocker:
        case WalkerTypeEgyptianInfantry: case WalkerTypeEgyptianArcher: case WalkerTypeEgyptianChariot: case WalkerTypeLumberjack: case WalkerTypeCarpenter: case WalkerTypeBricklayer: case WalkerTypeStoneMason:
        case WalkerTypeLaborer: case WalkerTypeWaterCarrier: case WalkerTypeReedGatherer: case WalkerTypeSledPuller: case WalkerTypePlaguedCitizen: case WalkerTypeTombArtisan:
            walker_assign_name(walker, counters, PHARAOH_NAME_CITIZEN, 128);
            return;
        case WalkerTypeHomeless:
            walker_assign_name(walker, counters, PHARAOH_NAME_HOMELESS, 32);
            return;
        case WalkerTypeTaxCollector:
            walker_assign_name(walker, counters, PHARAOH_NAME_TAX_COLLECTOR, 16);
            return;
        case WalkerTypeArchitect:
            walker_assign_name(walker, counters, PHARAOH_NAME_ARCHITECT, 16);
            return;
        case WalkerTypeFireMarshal:
            walker_assign_name(walker, counters, PHARAOH_NAME_FIREMAN, 16);
            return;
        case WalkerTypeJuggler: case WalkerTypeSenetPlayer: case WalkerTypeZookeeper:
            walker_assign_name(walker, counters, PHARAOH_NAME_ENTERTAINER, 32);
            return;
        case WalkerTypeMusician:
            walker_assign_name(walker, counters, PHARAOH_NAME_MUSICIAN, 32);
            return;
        case WalkerTypeDancer:
            walker_assign_name(walker, counters, PHARAOH_NAME_DANCER, 16);
            return;
        case WalkerTypeTradeCaravan: case WalkerTypeCaravanDonkey:
            walker_assign_name(walker, counters, PHARAOH_NAME_TRADE_CARAVAN, 16);
            return;
        case WalkerTypeTradeShip:
            walker_assign_name(walker, counters, PHARAOH_NAME_TRADE_SHIP, 16);
            return;
        case WalkerTypeProtester: case WalkerTypeCriminal:
            walker_assign_name(walker, counters, PHARAOH_NAME_LABORER, 16);
            return;
        case WalkerTypeBazaarTrader: case WalkerTypeBazaarBuyer:
            walker_assign_name(walker, counters, PHARAOH_NAME_MARKET, 32);
            return;
        case WalkerTypeTeacher: case WalkerTypeLibrarian:
            walker_assign_name(walker, counters, PHARAOH_NAME_TEACHER, 32);
            return;
        case WalkerTypeDentist: case WalkerTypePhysician: case WalkerTypeHerbalist:
            walker_assign_name(walker, counters, PHARAOH_NAME_HEALTH_WORKER, 32);
            return;
        case WalkerTypeEmbalmer:
            walker_assign_name(walker, counters, PHARAOH_NAME_EMBALMER, 16);
            return;
        case WalkerTypeScribe:
            walker_assign_name(walker, counters, PHARAOH_NAME_PATRICIAN, 32);
            return;
        case WalkerTypeSentry:
            walker_assign_name(walker, counters, PHARAOH_NAME_TOWER_SENTRY, 32);
            return;
        case WalkerTypeEnemyArcher: case WalkerTypeEnemyInfantry: case WalkerTypeEnemyChariot: {
            static const int16_t groups[12] = {
                PHARAOH_NAME_ENEMY_TYPE_0, PHARAOH_NAME_ENEMY_TYPE_1,
                PHARAOH_NAME_ENEMY_TYPE_2, PHARAOH_NAME_ENEMY_TYPE_3,
                PHARAOH_NAME_ENEMY_TYPE_4, PHARAOH_NAME_ENEMY_TYPE_5,
                PHARAOH_NAME_ENEMY_TYPE_6, PHARAOH_NAME_ENEMY_TYPE_7,
                300, 301, 302, 303
            };
            const int32_t enemy_type =
                formations[walker->herd_target_id_60].enemy_type;
            if (enemy_type < 0 || enemy_type >= 12) {
                walker->name_id = -1;
                walker->name_group = -1;
            } else {
                walker_assign_name(walker, counters, groups[enemy_type],
                    enemy_type == 3 ? 17 : 16);
            }
            return;
        }
        case WalkerTypeDeliveryBoy:
            walker_assign_name(walker, counters, PHARAOH_NAME_DELIVERY_BOY, 16);
            return;
        case WalkerTypeHunter:
            walker_assign_name(walker, counters, PHARAOH_NAME_HUNTER, 16);
            return;
        case WalkerTypeFerryBoat:
            walker_assign_name(walker, counters, PHARAOH_NAME_FERRY_BOAT, 16);
            return;
        case WalkerTypeConstable:
            walker_assign_name(walker, counters, PHARAOH_NAME_CONSTABLE, 16);
            return;
        case WalkerTypeMagistrate:
            walker_assign_name(walker, counters, PHARAOH_NAME_MAGISTRATE, 16);
            return;
        case WalkerTypeEnemyTransport: case WalkerTypeEnemyWarship: case WalkerTypeEgyptianWarship: case WalkerTypeEgyptianTransport:
            walker_assign_name(walker, counters, PHARAOH_NAME_ENEMY_SHIP, 16);
            return;
        case WalkerTypeBedouinInfantry:
            walker_assign_name(walker, counters, PHARAOH_NAME_BEDOUIN, 16);
            return;
        default:
            walker->name_group = -2;
            return;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x0046F120. */
void pharaoh_ferry_paths_clear_all(
    PharaohFerryPathRecord paths[PHARAOH_FERRY_QUEUE_COUNT])
{
    pharaoh_memory_fill_bytes((uint32_t *)(void *)paths,
        (uint32_t)(sizeof(*paths) * PHARAOH_FERRY_QUEUE_COUNT), 0);
}

/* Complete typed translation of Pharaoh.exe 0x0046F140. Slot zero is
 * reserved by the native ferry-route table. */
int32_t pharaoh_ferry_path_allocate(
    PharaohFerryPathRecord paths[PHARAOH_FERRY_QUEUE_COUNT])
{
    for (int32_t path_id = 1;
         path_id < PHARAOH_FERRY_QUEUE_COUNT; ++path_id) {
        if (paths[path_id].active == 0u) {
            pharaoh_memory_fill_bytes(
                (uint32_t *)(void *)&paths[path_id], sizeof(paths[path_id]), 0);
            paths[path_id].active = 1;
            return path_id;
        }
    }
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0046EFB0. */
void pharaoh_ferry_queues_clear_all(
    PharaohFerryQueueRecord queues[PHARAOH_FERRY_QUEUE_COUNT])
{
    pharaoh_memory_fill_bytes((uint32_t *)(void *)queues,
        (uint32_t)(sizeof(*queues) * PHARAOH_FERRY_QUEUE_COUNT), 0);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004AD340. */
void pharaoh_enemy_ship_sink(
    PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    pharaoh_walker_wait_tick(walkers, walker_id);
}

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004A3540. */
int32_t pharaoh_walker_train_leader(
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    return pharaoh_walker_find_chain_type_55(walkers, walker_id, &walker_id);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00495D30. */
void pharaoh_buyer_return_home(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int16_t *slot_walkers, int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    walker->action_state = MarketBuyerActionReturnHome;
    walker->destination_x = walker->source_x;
    walker->destination_y = walker->source_y;
    pharaoh_walker_detach_slot_link(walkers, slot_walkers, walker_id);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B4760. */
void pharaoh_walker_init_scenario(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int32_t *highest_id, int32_t *cleared_counter)
{
    int32_t walker_id;
    for (walker_id = 0; walker_id < PHARAOH_WALKER_RECORD_COUNT; ++walker_id)
        pharaoh_memory_fill_bytes((uint32_t *)(void *)&walkers[walker_id],
            sizeof(walkers[walker_id]), 0);
    *highest_id = 0;
    *cleared_counter = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B8290. */
void pharaoh_formation_clear_all(
    PharaohFormationTotalsRecord formations[50], int32_t *last_id_in_use,
    int32_t *reserved_count, int32_t *legion_count)
{
    int32_t formation_id;
    for (formation_id = 0; formation_id < 50; ++formation_id)
        pharaoh_memory_fill_bytes((uint32_t *)(void *)&formations[formation_id],
            sizeof(formations[formation_id]), 0);
    *last_id_in_use = 0;
    *reserved_count = 0;
    *legion_count = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B1DA0. */
void pharaoh_walker_combat_resume_activity_after_attack(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int16_t *slot_walkers, int32_t walker_id)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    walker->combat_flag_08b = 0;
    walker->action_state = walker->action_state_before_6_7;
    walker->combat_value_090 = 0;
    walker->combat_value_08c = 0;
    walker->combat_value_08e = 0;
    pharaoh_walker_detach_slot_link(walkers, slot_walkers, walker_id);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004BF920. */
void pharaoh_laborer_arrive_at_farm(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    PharaohBuildingTypeRecord *buildings,
    const PharaohBuildingModelRecord *models,
    int32_t city_locusts_countdown, int32_t walker_id)
{
    PharaohWalkerQueryRecord *const walker = &walkers[walker_id];
    const int32_t destination_id = walker->entertainment_building_id;
    const int32_t source_id = walker->building_id;

    if (!pharaoh_building_is_farm(buildings, destination_id)) {
        buildings[source_id].runtime_value_a8 = 0x20;
        return;
    }

    walker->state = 2;
    if (city_locusts_countdown != 0) return;

    buildings[source_id].runtime_value_a7 = 0x20;
    buildings[destination_id].runtime_value_a7 = 0x60;
    ++buildings[destination_id].runtime_value_a6;
    buildings[destination_id].runtime_value_b4 = 0;
    buildings[destination_id].num_workers = (int16_t)
        models[buildings[destination_id].building_type].laborers;
}

uint8_t pharaoh_sphinx_walker_is_working_on(
    const PharaohWalkerQueryRecord *walkers,const int16_t *grid,
    const int16_t *types,uint32_t walker_type)
{ return pharaoh_sphinx_walker_is_working_on_borrowed(walkers,grid,types,sizeof(*types),walker_type); }
uint8_t pharaoh_obelisk_walker_is_working_on(
    const PharaohWalkerQueryRecord *walkers,const int16_t *grid,
    const int16_t *types,uint32_t walker_type,int32_t building_id)
{ return pharaoh_obelisk_walker_is_working_on_borrowed(walkers,grid,types,sizeof(*types),walker_type,building_id); }
