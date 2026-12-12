/* Pyramid walker work ticks. */
#include "pharaoh/monuments/pyramid_workers.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/monuments/pyramid_work_queries.h"
#include "pharaoh/core/x87_numeric.h"
#include "pharaoh/ui/unit_command_ui.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/monuments/stages.h"

_Static_assert(offsetof(PharaohWalkerQueryRecord, x) == 0x14 &&
    offsetof(PharaohWalkerQueryRecord, grid_offset) == 0x20 &&
    offsetof(PharaohWalkerQueryRecord, destination_x) == 0x24 &&
    offsetof(PharaohWalkerQueryRecord, wait_ticks) == 0x36 &&
    offsetof(PharaohWalkerQueryRecord, monument_from_building) == 0x4a &&
    offsetof(PharaohWalkerQueryRecord, monument_to_building) == 0x4e &&
    offsetof(PharaohWalkerQueryRecord, monument_to_position) == 0x50,
    "native monument worker motion fields");

_Static_assert(offsetof(PharaohWalkerQueryRecord, monument_travel_progress) == 0x52 &&
    offsetof(PharaohWalkerQueryRecord, monument_travel_length) == 0x54 &&
    offsetof(PharaohWalkerQueryRecord, monument_action_120) == 0x120 &&
    offsetof(PharaohBuildingTypeRecord, subtype) == 0x12 &&
    offsetof(PharaohBuildingTypeRecord, pyramid_size_variant) == 0x54,
    "native monument travel fields");

static uint32_t monument_cell(const PharaohMonumentWorkerMotionContext *c,
    int32_t x, int32_t y)
{
    return *c->map_origin + (uint32_t)y * 228u + (uint32_t)x;
}

static int32_t monument_mul_div(int32_t delta, int32_t progress, int32_t length)
{
    const uint32_t bits = (uint32_t)delta * (uint32_t)progress;
    const int64_t product = (bits & UINT32_C(0x80000000)) != 0
        ? (int64_t)bits - INT64_C(0x100000000) : (int64_t)bits;
    return (int32_t)(product / length);
}

static void monument_probe_neighbor(const PharaohMonumentWorkerMotionContext *c,
    uint32_t cell, uint32_t row, int32_t first, int32_t last,
    int32_t *x, int32_t *y)
{
    const int32_t *const offsets = c->neighbor_offsets + row * 3u;
    for (int32_t i = 0; i < 3; ++i) {
        const uint32_t probe = cell + (uint32_t)offsets[i];
        const int32_t candidate = c->building_id_grid[probe];
        if (candidate >= first && candidate <= last) {
            *x = c->buildings[candidate].x;
            *y = c->buildings[candidate].y;
            break;
        }
    }
}

/* 0x004F02F0 */
void pharaoh_monument_worker_begin_travel(
    PharaohMonumentWorkerMotionContext *c, int32_t walker_id,
    int32_t building_id, uint16_t position, uint8_t select_action)
{
    PharaohWalkerQueryRecord *const walker = &c->walkers[walker_id];
    const PharaohBuildingTypeRecord *const destination = &c->buildings[building_id];
    const int32_t old_source = walker->monument_from_building;
    walker->monument_from_building = walker->monument_to_building;
    walker->monument_from_position = walker->monument_to_position;
    walker->monument_to_building = (int16_t)building_id;
    walker->monument_to_position = (int16_t)position;
    const int32_t x = destination->x;
    const int32_t y = destination->y;
    walker->destination_x = (int16_t)x;
    walker->destination_y = (int16_t)y;
    walker->destination_grid_offset = destination->grid_offset;
    const uint32_t dx = (uint32_t)(int32_t)walker->destination_x -
        (uint32_t)(int32_t)walker->x;
    const uint32_t dy = (uint32_t)(int32_t)walker->destination_y -
        (uint32_t)(int32_t)walker->y;
    walker->monument_travel_progress = 0;
    const uint32_t length = (uint32_t)pharaoh_x87_sqrt_truncate_i32(
        (int32_t)(dx * dx + dy * dy));
    walker->monument_travel_length = (int16_t)(uint16_t)(length * 15u);
    const PharaohBuildingTypeRecord *const previous = &c->buildings[old_source];
    const PharaohUnitDirectionResult direction = pharaoh_unit_target_direction(
        previous->x, previous->y, x, y);
    walker->direction = direction.direction;
    if (select_action == 0) {
        return;
    }
    const uint32_t kind = destination->pyramid_size_variant;
    const uint32_t index = *c->pyramid_style == 5u
        ? kind * 36u + (uint32_t)destination->subtype
        : kind * 144u + (uint32_t)destination->subtype;
    const int32_t *const shapes = *c->pyramid_style == 5u
        ? c->mastaba_shapes : c->pyramid_shapes;
    int32_t shape = shapes[index * 2u];
    const uint32_t rotation = *c->view_orientation / 2u;
    if (shape < 4) {
        shape = (int32_t)((uint32_t)shape + rotation);
        if (shape >= 4) shape -= 4;
    } else if (shape < 8) {
        shape = (int32_t)((uint32_t)shape + rotation);
        if (shape >= 8) shape -= 4;
    }
    switch (shape) {
    case 0: case 1: case 4: case 7:
        walker->monument_action_120 = 3;
        break;
    default:
        walker->monument_action_120 = 2;
        break;
    }
}

static int32_t monument_squared_distance(int32_t x, int32_t y,
    const PharaohBuildingTypeRecord *building)
{
    const uint32_t dx = (uint32_t)x - (uint32_t)(int32_t)building->x;
    const uint32_t dy = (uint32_t)y - (uint32_t)(int32_t)building->y;
    return (int32_t)(dx * dx + dy * dy);
}

static void pyramid_select_fail(PharaohWalkerQueryRecord *walker, uint8_t failed_state)
{
    walker->action_state = failed_state;
    walker->monument_action_120 = 0;
}

/* 0x004F0EF0 */
void pharaoh_pyramid_worker_select_piece(
    PharaohPyramidWorkerSelectionContext *c, int32_t walker_id,
    uint8_t refresh_position, uint8_t failed_state,
    uint8_t ready_state, uint8_t travelling_state)
{
    PharaohMonumentWorkerMotionContext *const motion = c->motion;
    PharaohPyramidSummaryContext *const summary = c->summary;
    PharaohWalkerQueryRecord *const walker = &motion->walkers[walker_id];
    int32_t building_id = motion->building_id_grid[walker->grid_offset];
    PharaohBuildingTypeRecord *building = &motion->buildings[building_id];
    int32_t best = 0, best_score = 0;
    uint8_t best_pair = 0, best_worker = 0;
    if (building->building_type != BuildingPyramid) {
        pyramid_select_fail(walker, failed_state);
        return;
    }
    int32_t root = building_id - building->subtype;
    pharaoh_pyramid_collect_work_pieces(summary->buildings, root,
        (uint32_t)*summary->style, summary->part_counts,
        summary->mastaba_part_counts, summary->frontier_parts,
        summary->frontier_count);
    if (*summary->frontier_count < 1) {
        pyramid_select_fail(walker, failed_state);
        return;
    }
    int32_t anchor = summary->frontier_parts[0];
    building = &motion->buildings[anchor];
    anchor -= building->subtype;
    const int32_t position = (int32_t)building->pyramid_work_column +
        (int32_t)building->pyramid_work_row * 6;
    if (refresh_position != 0) {
        walker->monument_to_position = (int16_t)position;
    }
    if (position != walker->monument_to_position) {
        pyramid_select_fail(walker, failed_state);
        return;
    }
    const uint32_t kind = motion->buildings[root].pyramid_size_variant;
    const uint32_t count = *motion->pyramid_style == 5u ? 16u : 60u;
    const PharaohPyramidWorkSelectionEntry *const table =
        (*motion->pyramid_style == 5u ? c->mastaba_selection : c->pyramid_selection) +
        kind * count;
    root = anchor;
    for (uint32_t i = 0; i < count; ++i) {
        anchor = (int32_t)((uint32_t)root + (uint32_t)table[i].part_offset);
        if (table[i].position >= position) break;
    }
    building = &motion->buildings[anchor];
    const int32_t x = building->x;
    const int32_t y = building->y;
    for (int32_t i = 0; i < *summary->frontier_count; ++i) {
        const int32_t candidate = summary->frontier_parts[i];
        uint8_t has_pair = pharaoh_pyramid_piece_has_pending_work(
            summary->buildings, candidate, (uint32_t)*summary->style,
            summary->bent_half_layer_bytes);
        const int32_t mode = *summary->style;
        if (mode == 2) {
            if (walker->type == WalkerTypeBricklayer) {
                if (has_pair == 0) continue;
            } else if (has_pair != 0) {
                continue;
            }
        } else if (mode != 1 && mode != 3 && mode != 4 && mode != 5) {
            continue;
        }
        building = &motion->buildings[candidate];
        int32_t score = monument_squared_distance(x, y, building);
        uint8_t second_side;
        const int32_t pair = pharaoh_pyramid_find_paired_work_piece(
            summary->buildings, candidate, (uint32_t)*summary->style,
            c->pyramid_pairs, c->mastaba_pairs, summary->frontier_parts,
            *summary->frontier_count, &second_side);
        has_pair = (uint8_t)(pair > 0);
        if (has_pair != 0) {
            const int32_t paired_score = monument_squared_distance(
                x, y, &motion->buildings[pair]);
            if (score < paired_score) score = paired_score;
        }
        score = (int32_t)((uint32_t)score * 2u);
        const uint8_t has_worker = (uint8_t)(pharaoh_pyramid_pair_waiting_mason(
            summary->buildings, motion->walkers, candidate,
            (uint32_t)*summary->style, c->pyramid_pairs, c->mastaba_pairs,
            summary->frontier_parts, *summary->frontier_count) > 0);
        if (best != 0) {
            const int32_t best_owner = motion->buildings[best].pyramid_worker_id_64;
            const int32_t owner = building->pyramid_worker_id_64;
            uint8_t prefer_unclaimed = 0;
            if (best_owner > 0 && best_owner != walker_id) {
                if (owner == 0 || owner == walker_id) prefer_unclaimed = 1;
            } else if (owner != 0 && owner != walker_id) {
                continue;
            }
            if (prefer_unclaimed == 0) {
                if (score < best_score) continue;
                if (score == best_score && !((has_worker != 0 && best_worker == 0) ||
                        (has_pair != 0 && best_pair == 0))) continue;
            }
        }
        best = candidate;
        best_score = score;
        best_worker = has_worker;
        best_pair = has_pair;
    }
    if (best == 0) {
        pyramid_select_fail(walker, failed_state);
        return;
    }
    building = &motion->buildings[best];
    const int32_t owner = building->pyramid_worker_id_64;
    if (owner != 0 && owner != walker_id &&
            pharaoh_pyramid_worker_claim_active(summary, best) != 0) {
        pyramid_select_fail(walker, failed_state);
        return;
    }
    if (building->pyramid_work_phase == 1u) {
        building->pyramid_worker_id_64 = 0;
        walker->action_state = ready_state;
        return;
    }
    building->pyramid_worker_id_64 = (int16_t)walker_id;
    walker->monument_action_120 = 4;
    walker->action_state = travelling_state;
    pharaoh_monument_worker_begin_travel(motion, walker_id, best,
        (uint16_t)walker->monument_from_position, 0);
}

static uint8_t pyramid_waiting_mason(const PharaohWalkerQueryRecord *walker)
{
    return (uint8_t)((walker->type == WalkerTypeStoneMason && walker->action_state == StonemasonActionWaiting) ||
        (walker->type == WalkerTypeBricklayer && walker->action_state == BricklayerActionWaiting));
}

static uint8_t pyramid_laborer_on_way(const PharaohWalkerQueryRecord *walker)
{
    uint8_t state = walker->action_state;
    if (state == 6u || state == 7u) state = walker->action_state_before_6_7;
    return (uint8_t)(state == LaborerActionWaitingForMason || state == LaborerActionOnPyramidRamp ||
        state == LaborerActionTravellingOnPyramid || state == LaborerActionResting ||
        state == LaborerActionHaulingToPyramid || state == LaborerActionWaitingForTeam);
}

/* 0x004F29E0 */
int32_t pharaoh_pyramid_find_waiting_mason(
    PharaohPyramidWorkerSelectionContext *c, int32_t building_id,
    uint8_t detach_waiting)
{
    PharaohPyramidSummaryContext *const summary = c->summary;
    PharaohBuildingTypeRecord *const buildings = summary->buildings;
    PharaohWalkerQueryRecord *const walkers = c->motion->walkers;
    const int32_t root = building_id - buildings[building_id].subtype;
    pharaoh_pyramid_collect_work_pieces(buildings, root,
        (uint32_t)*summary->style, summary->part_counts,
        summary->mastaba_part_counts, summary->frontier_parts,
        summary->frontier_count);
    c->frontier_sort->buildings =
        (PharaohPyramidBuildingRecord *)(void *)buildings;
    c->frontier_sort->frontier_parts = summary->frontier_parts;
    c->frontier_sort->frontier_count = *summary->frontier_count;
    c->frontier_sort->pyramid_style = *summary->style;
    c->frontier_sort->regular_layouts =
        (const PharaohPyramidLayoutEntry *)(const void *)c->pyramid_selection;
    c->frontier_sort->mastaba_layouts =
        (const PharaohPyramidLayoutEntry *)(const void *)c->mastaba_selection;
    pharaoh_pyramid_sort_work_list(c->frontier_sort);
    for (int32_t i = 0; i < *summary->frontier_count; ++i) {
        const int32_t piece = summary->frontier_parts[i];
        if (pharaoh_pyramid_part_is_pair_second(buildings, piece,
                (uint32_t)*summary->style, c->pyramid_pairs, c->mastaba_pairs,
                summary->frontier_parts, *summary->frontier_count) != 0) {
            continue;
        }
        PharaohBuildingTypeRecord *const part = &buildings[piece];
        const int32_t owner = part->pyramid_worker_id_64;
        if (owner == 0) continue;
        if (pharaoh_pyramid_worker_claim_active(summary, piece) == 0) {
            if (part->pyramid_worker_id_64 != 0) part->pyramid_worker_id_64 = 0;
            continue;
        }
        PharaohWalkerQueryRecord *const mason = &walkers[owner];
        if (pyramid_waiting_mason(mason) == 0) continue;
        const int32_t linked = mason->leading_walker_id;
        uint8_t has_link = 0, busy = 0;
        if (linked != 0 && pharaoh_pyramid_linked_worker_active(
                walkers, linked, owner) != 0) {
            has_link = 1;
            busy = pyramid_laborer_on_way(&walkers[linked]);
        }
        /* Native deliberately treats -1 (no paired piece) as nonzero here. */
        if (pharaoh_pyramid_pair_waiting_mason(buildings, walkers, piece,
                (uint32_t)*summary->style, c->pyramid_pairs, c->mastaba_pairs,
                summary->frontier_parts, *summary->frontier_count) != 0) {
            if (has_link == 0) return owner;
            if (busy == 0 && detach_waiting != 0) {
                mason->leading_walker_id = 0;
                return owner;
            }
        }
    }
    return 0;
}

static uint8_t pyramid_piece_available(
    const PharaohPyramidWorkerSelectionContext *c, int32_t building_id)
{
    const int32_t owner = c->motion->buildings[building_id].pyramid_worker_id_64;
    if (owner <= 0) return 1;
    const PharaohWalkerQueryRecord *const walker = &c->motion->walkers[owner];
    if (walker->type == WalkerTypeStoneMason && walker->action_state == StonemasonActionWorking) return 0;
    if (walker->type == WalkerTypeBricklayer && walker->action_state == BricklayerActionWorking) return 0;
    return 1;
}

/* 0x004F2230 */
void pharaoh_pyramid_stonemason_arrive_part(
    PharaohPyramidWorkerSelectionContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *const walker = &c->motion->walkers[walker_id];
    PharaohPyramidSummaryContext *const summary = c->summary;
    if (walker->monument_action_120 < 1) {
        walker->action_state = StonemasonActionGoingHome;
        return;
    }
    if (pharaoh_monument_worker_advance_travel(c->motion, walker_id, 1) != 1) return;
    pharaoh_monument_worker_snap_to_target(c->motion, walker_id);
    const int32_t original = walker->monument_to_building;
    pharaoh_pyramid_collect_work_pieces(summary->buildings,
        original - summary->buildings[original].subtype,
        (uint32_t)*summary->style, summary->part_counts,
        summary->mastaba_part_counts, summary->frontier_parts,
        summary->frontier_count);
    for (int32_t i = 0; i < *summary->frontier_count; ++i) {
        const int32_t piece = summary->frontier_parts[i];
        if (piece == original && pyramid_piece_available(c, piece) != 0) {
            walker->action_state = StonemasonActionWorking;
            walker->wait_ticks = 0;
            summary->buildings[piece].pyramid_worker_id_64 = (int16_t)walker_id;
            return;
        }
    }
    int32_t current = original;
    for (;;) {
        for (int32_t i = 0; i < *summary->frontier_count; ++i) {
            const int32_t piece = summary->frontier_parts[i];
            if (piece == current && pyramid_piece_available(c, piece) != 0) {
                const uint16_t position = (uint16_t)walker->monument_to_position;
                summary->buildings[piece].pyramid_worker_id_64 = (int16_t)walker_id;
                const int32_t next = pharaoh_pyramid_next_work_piece(
                    summary->buildings, original, c->work_segments);
                pharaoh_monument_worker_begin_travel(c->motion, walker_id,
                    next, position, 1);
                return;
            }
        }
        current = pharaoh_pyramid_next_work_piece(
            summary->buildings, current, c->work_segments);
        if (current == original) {
            walker->action_state = StonemasonActionGoingHome;
            walker->monument_action_120 = 0;
            return;
        }
    }
}

/* 0x004F2960 */
void pharaoh_pyramid_laborer_deliver_block(
    PharaohPyramidWorkerSelectionContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *const walkers = c->motion->walkers;
    PharaohPyramidSummaryContext *const summary = c->summary;
    const int32_t part = c->motion->building_id_grid[
        walkers[walker_id].destination_grid_offset];
    pharaoh_pyramid_collect_work_pieces(summary->buildings,
        part - summary->buildings[part].subtype, (uint32_t)*summary->style,
        summary->part_counts, summary->mastaba_part_counts,
        summary->frontier_parts, summary->frontier_count);
    const int32_t mason_id = pharaoh_pyramid_pair_waiting_mason(
        summary->buildings, walkers, part, (uint32_t)*summary->style,
        c->pyramid_pairs, c->mastaba_pairs, summary->frontier_parts,
        *summary->frontier_count);
    if (mason_id > 0) {
        PharaohWalkerQueryRecord *const mason = &walkers[mason_id];
        if (mason->type == WalkerTypeBricklayer) mason->action_state = BricklayerActionWorking;
        else if (mason->type == WalkerTypeStoneMason) mason->action_state = StonemasonActionWorking;
        mason->wait_ticks = 0;
    }
}

/* 0x004F1D10 */
uint8_t pharaoh_monument_worker_advance_travel(
    PharaohMonumentWorkerMotionContext *c, int32_t walker_id, int16_t amount)
{
    PharaohWalkerQueryRecord *const walker = &c->walkers[walker_id];
    int32_t progress, length, x, y;
    uint32_t cell;

    if (walker->monument_travel_length < 1) {
        return 1;
    }
    walker->monument_travel_progress = (int16_t)(
        (uint16_t)walker->monument_travel_progress + (uint16_t)amount);
    progress = walker->monument_travel_progress;
    length = walker->monument_travel_length;
    const uint8_t complete = (uint8_t)(progress >= length);
    if (complete != 0) {
        walker->monument_travel_progress = (int16_t)length;
    }

    const int32_t from = walker->monument_from_building;
    const int32_t to = walker->monument_to_building;
    const PharaohBuildingTypeRecord *const source = &c->buildings[from];
    const PharaohBuildingTypeRecord *const destination = &c->buildings[to];
    if (from != 0) {
        const PharaohUnitDirectionResult direction = pharaoh_unit_target_direction(
            source->x, source->y, destination->x, destination->y);
        walker->direction = direction.direction;
    } else {
        walker->direction = 0;
    }

    const uint32_t rotation = *c->view_orientation / 2u;
    if (from == 0) {
        x = destination->x;
        y = destination->y;
        cell = monument_cell(c, x, y);
    } else if (walker->monument_action_120 == 4) {
        const int32_t first = from - source->subtype;
        const uint32_t kind = source->pyramid_size_variant;
        const uint32_t *const counts = *c->pyramid_style == 5u
            ? c->mastaba_part_counts : c->pyramid_part_counts;
        const int32_t last = (int32_t)(counts[kind] + (uint32_t)first - 1u);
        x = source->x;
        y = source->y;
        progress = walker->monument_travel_progress;
        length = walker->monument_travel_length;
        y = (int32_t)((uint32_t)y + (uint32_t)monument_mul_div(
            destination->y - y, progress, length));
        x = (int32_t)((uint32_t)x + (uint32_t)monument_mul_div(
            destination->x - x, progress, length));
        cell = monument_cell(c, x, y);
        const PharaohBuildingTypeRecord *selected =
            &c->buildings[c->building_id_grid[cell]];
        x = selected->x;
        y = selected->y;
        cell = (uint32_t)selected->grid_offset;
        monument_probe_neighbor(c, cell, rotation, first, last, &x, &y);
        cell = monument_cell(c, x, y);
    } else {
        const uint32_t kind = source->pyramid_size_variant;
        const uint32_t selected_index = *c->pyramid_style == 5u
            ? kind * 36u + (uint32_t)source->subtype
            : kind * 144u + (uint32_t)source->subtype;
        const int32_t *const shapes = *c->pyramid_style == 5u
            ? c->mastaba_shapes : c->pyramid_shapes;
        int32_t shape = shapes[selected_index * 2u];
        if (shape < 4) {
            shape = (int32_t)((uint32_t)shape + rotation);
            if (shape >= 4) shape -= 4;
        } else if (shape < 8) {
            shape = (int32_t)((uint32_t)shape + rotation);
            if (shape >= 8) shape -= 4;
        }
        int32_t facing = (int32_t)((uint32_t)(int32_t)(int8_t)
            c->walkers[*c->current_walker_id].direction - *c->view_orientation + 1u);
        if (facing < 0) facing += 8;
        const PharaohBuildingTypeRecord *selected = source;
        if (shape == 1 || shape == 3 ||
                (shape == 5 && facing >= 2 && facing <= 5)) {
            selected = destination;
        }
        x = selected->x;
        y = selected->y;
        cell = (uint32_t)selected->grid_offset;
        if (shape == 0 || shape == 7) {
            const int32_t first = from - source->subtype;
            const uint32_t *const counts = *c->pyramid_style == 5u
                ? c->mastaba_part_counts : c->pyramid_part_counts;
            const int32_t last = (int32_t)(counts[kind] + (uint32_t)first - 1u);
            monument_probe_neighbor(c, (uint32_t)source->grid_offset,
                (rotation - 2u) & 3u, first, last, &x, &y);
            cell = monument_cell(c, x, y);
        }
    }

    if (walker->x != x || walker->y != y) {
        pharaoh_walker_detach_from_tile(c->tile_chains, walker_id);
        walker->x = (int16_t)x;
        walker->y = (int16_t)y;
        walker->grid_offset = (int32_t)cell;
        pharaoh_walker_attach_to_tile(c->tile_chains, walker_id);
    } else {
        walker->x = (int16_t)x;
        walker->y = (int16_t)y;
        walker->grid_offset = (int32_t)cell;
    }
    return complete;
}

/* 0x004F2410 */
void pharaoh_monument_worker_snap_to_target(
    PharaohMonumentWorkerMotionContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *const walker = &c->walkers[walker_id];
    pharaoh_walker_detach_from_tile(c->tile_chains, walker_id);
    const PharaohWalkerQueryRecord *const current =
        &c->walkers[*c->current_walker_id];
    walker->x = current->destination_x;
    walker->y = current->destination_y;
    walker->grid_offset = current->destination_grid_offset;
    pharaoh_walker_attach_to_tile(c->tile_chains, walker_id);
    const PharaohBuildingTypeRecord *const target =
        &c->buildings[walker->monument_to_building];
    walker->monument_to_position = (int16_t)(
        target->pyramid_work_column + target->pyramid_work_row * 6u);
    walker->wait_ticks = 0;
}

enum { ACTION_LEAVE = 0x0b, RAMP_TICKS = 0x1e };

void pharaoh_pyramid_carpenter_work_tick(PharaohPyramidConstructionContext *c,
    PharaohWalkerQueryRecord *walkers, int32_t part, int32_t walker_id)
{
    PharaohPyramidSummaryContext *s = c->summary;
    PharaohBuildingTypeRecord *b = &s->buildings[part];
    PharaohWalkerQueryRecord *w = &walkers[walker_id];

    if (pharaoh_pyramid_available_worker_slot(s->buildings, part, (uint32_t)*s->style,
            s->descriptor_counts, s->descriptors) != 0 &&
            (b->pyramid_worker_id_64 == walker_id ||
                pharaoh_pyramid_worker_claim_active(s, part) == 0)) {
        if (++w->wait_ticks >= RAMP_TICKS) {
            pharaoh_pyramid_build_ramp(c, part);
            w->action_state = ACTION_LEAVE;
            b->pyramid_worker_id_64 = 0;
            w->pyramid_walk_mode = 0;
        }
        return;
    }
    w->action_state = ACTION_LEAVE;
    w->pyramid_walk_mode = 0;
}

enum { SUN_PARTS = 100, PART_STRIDE = 13, WORK_TICKS = 0x31 };

static int32_t sun_kind(const PharaohSunTempleWorkContext *c, int32_t part)
{
    return c->part_kinds[part * PART_STRIDE];
}

static void set_root_flag(PharaohBuildingTypeRecord *root, uint32_t flag)
{
    root->complex_progress_flags |= flag;
}

void pharaoh_sun_temple_walker_work_tick(PharaohSunTempleWorkContext *c, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const int32_t kind = sun_kind(c, b->subtype);
    const int32_t stage = b->monument_stage;
    PharaohBuildingTypeRecord *root;

    if (kind < 0 || kind > 0x0c) {
        return;
    }
    if (kind == 0) {
        pharaoh_sun_temple_walker_work_tick_spot(c->spots, building_id, walker_id, done_action);
        return;
    }
    if (kind == 1 && w->wait_ticks < 0) {
        w->wait_ticks = 0;
    }
    if (++w->wait_ticks <= WORK_TICKS) {
        return;
    }
    b->monument_stage = stage + 1;
    pharaoh_sun_temple_update_map(c->images, building_id);
    root = &c->buildings[building_id - b->subtype];
    if (kind == 1) {
        if (b->monument_stage == 2) {
            set_root_flag(root, 4);
        }
    } else if (kind <= 7) {
        if (b->monument_stage == 2) {
            int32_t part = 0;
            for (; part < SUN_PARTS; ++part) {
                const int32_t k = sun_kind(c, part);
                if (k >= 2 && k <= 7 && root[part].monument_stage < 2) {
                    break;
                }
            }
            if (part == SUN_PARTS) {
                set_root_flag(root, 8);
            }
        }
    } else if (kind <= 0x0b) {
        int started = 1, finished = 1;
        for (int32_t part = 0; part < SUN_PARTS; ++part) {
            const int32_t k = sun_kind(c, part);
            if (k >= 8 && k <= 0x0b) {
                if (root[part].monument_stage == 0) {
                    started = 0;
                }
                if (root[part].monument_stage < 2) {
                    finished = 0;
                }
            }
        }
        if (started) {
            set_root_flag(root, 2);
        }
        if (finished) {
            set_root_flag(root, 0x10);
        }
    } else if (b->monument_stage == 4) {
        set_root_flag(root, 0x20);
    }
    b->monument_worker_id = 0;
    w->action_state = done_action;
}

enum { SMALL_OBELISK = 0xcf, OBELISK_DONE = 100 };

static int32_t obelisk_rows(const PharaohBuildingTypeRecord *b)
{
    return b->building_type != SMALL_OBELISK ? 18 : 10;
}

static PharaohObeliskWorkEntry *obelisk_entries(PharaohObeliskWorkContext *c,
    const PharaohBuildingTypeRecord *b)
{
    return b->building_type != SMALL_OBELISK ? c->large_entries : c->small_entries;
}

/* 0x004E5B20 with its inline step 0x004E5AE0 (67 / rows + 0.5, truncated):
   advance the BYTE progress +0x55 to at most 100 and redraw. */
uint8_t pharaoh_obelisk_add_progress(PharaohObeliskWorkContext *c, int32_t building_id)
{
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    uint8_t progress;

    if (b->pyramid_work_phase == OBELISK_DONE) {
        return 1;
    }
    progress = (uint8_t)(b->pyramid_work_phase +
        (uint8_t)(int32_t)(67.0 / (double)obelisk_rows(b) + 0.5));
    b->pyramid_work_phase = progress > OBELISK_DONE ? OBELISK_DONE : progress;
    pharaoh_construction_obelisk_update_image(c->support, building_id, b->x, b->y);
    return b->pyramid_work_phase == OBELISK_DONE;
}

/* 0x004E5D10 */
void pharaoh_obelisk_walker_work_tick(PharaohObeliskWorkContext *c, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    PharaohObeliskWorkEntry *entry = NULL;

    w->is_ghost = 1;
    for (int32_t i = 0; i < obelisk_rows(b); ++i) {
        PharaohObeliskWorkEntry *e = &obelisk_entries(c, b)[i];
        if (e->spot->walker_id == walker_id) {
            if (e->part != pharaoh_building_obelisk_part_number(c->buildings, building_id)) {
                w->action_state = done_action;
                return;
            }
            entry = e;
            break;
        }
    }
    if (entry == NULL) {
        for (int32_t i = 0;; ++i) {
            PharaohObeliskWorkEntry *e;
            if (i >= obelisk_rows(b)) {
                w->action_state = done_action;
                return;
            }
            e = &obelisk_entries(c, b)[i];
            if (e->spot->walker_id == 0 &&
                    e->part == pharaoh_building_obelisk_part_number(c->buildings, building_id) &&
                    e->walker_type == (int32_t)w->type && e->spot->work_remaining > 0) {
                entry = e;
                break;
            }
        }
    }
    if (entry->spot->walker_id == 0) {
        pharaoh_monument_spot_attach_figure((PharaohMonumentSpotAssignment *)(void *)entry->spot,
            c->walkers, walker_id);
        pharaoh_monument_spot_start(entry->spot, 0, c->scripts, c->script_count, c->random);
    }
    if (--entry->spot->work_remaining < 1) {
        (void)pharaoh_obelisk_add_progress(c, building_id);
        w->action_state = done_action;
    }
}

static void pair_refresh_frontier(PharaohPyramidWorkerSelectionContext *c, int32_t root)
{
    PharaohPyramidSummaryContext *const s = c->summary;
    pharaoh_pyramid_collect_work_pieces(s->buildings, root, (uint32_t)*s->style,
        s->part_counts, s->mastaba_part_counts, s->frontier_parts, s->frontier_count);
    c->frontier_sort->buildings = (PharaohPyramidBuildingRecord *)(void *)s->buildings;
    c->frontier_sort->frontier_parts = s->frontier_parts;
    c->frontier_sort->frontier_count = *s->frontier_count;
    c->frontier_sort->pyramid_style = *s->style;
    c->frontier_sort->regular_layouts =
        (const PharaohPyramidLayoutEntry *)(const void *)c->pyramid_selection;
    c->frontier_sort->mastaba_layouts =
        (const PharaohPyramidLayoutEntry *)(const void *)c->mastaba_selection;
    pharaoh_pyramid_sort_work_list(c->frontier_sort);
}

static int32_t pair_frontier_index(const PharaohPyramidSummaryContext *s, int32_t part)
{
    for (int32_t i = 0; i < *s->frontier_count; ++i) {
        if (s->frontier_parts[i] == part) return i;
    }
    return 999;
}

static uint8_t pair_lead_delivering(const PharaohWalkerQueryRecord *lead)
{
    const uint8_t a = lead->action_state;
    return (uint8_t)(lead->type == WalkerTypeLaborer &&
        (a == 0x0fu || a == 0x10u || a == 0x1eu || a == 0x11u));
}

/* 0x004F2CF0: a laborer bringing material to a pyramid takes (or keeps) a
   waiting mason, then swaps partners with the mason whose part comes earliest
   in the sorted frontier and whose laborer carries the same resource. */
void pharaoh_pyramid_laborer_pair_with_mason(
    PharaohPyramidWorkerSelectionContext *c, int32_t walker_id)
{
    PharaohPyramidSummaryContext *const s = c->summary;
    PharaohBuildingTypeRecord *const buildings = s->buildings;
    PharaohWalkerQueryRecord *const walkers = c->motion->walkers;
    const int16_t *const grid = c->motion->building_id_grid;
    PharaohWalkerQueryRecord *const w = &walkers[walker_id];
    const int32_t building_id = grid[w->destination_grid_offset];
    int32_t root, partner, target, start, best, best_mason = 0, best_lead = 0;
    uint8_t variant;

    if (building_id == 0 || buildings[building_id].building_type != BuildingPyramid) {
        return;
    }
    root = building_id - buildings[building_id].subtype;
    variant = buildings[root].pyramid_size_variant;
    partner = w->leading_walker_id;
    if (partner == 0 || grid[walkers[partner].destination_grid_offset] == 0 ||
            pharaoh_pyramid_worker_claim_active(s,
                grid[walkers[partner].destination_grid_offset]) == 0) {
        partner = pharaoh_pyramid_find_waiting_mason(c, building_id, 1);
        if (partner == 0) {
            return;
        }
        w->leading_walker_id = (int16_t)partner;
        walkers[partner].leading_walker_id = (int16_t)walker_id;
    }
    target = grid[walkers[partner].destination_grid_offset];
    pair_refresh_frontier(c, root);
    start = -1;
    for (int32_t i = 0; i < *s->frontier_count; ++i) {
        if (s->frontier_parts[i] == target) {
            start = i;
            break;
        }
    }
    if (start <= 0) {
        return;
    }
    best = start;
    for (int32_t part = root;; ++part) {
        const int32_t count = *s->style == 5 ? s->mastaba_part_counts[variant] :
            s->part_counts[variant];
        int32_t mason, lead, position;

        if (count + root <= part) {
            break;
        }
        mason = buildings[part].pyramid_worker_id_64;
        if (mason == 0 || pharaoh_pyramid_part_is_pair_second(buildings, part,
                (uint32_t)*s->style, c->pyramid_pairs, c->mastaba_pairs,
                s->frontier_parts, *s->frontier_count) != 0 ||
                pyramid_waiting_mason(&walkers[mason]) == 0) {
            continue;
        }
        lead = walkers[mason].leading_walker_id;
        if (lead == walker_id) {
            continue;
        }
        if (lead != 0) {
            if (walkers[lead].leading_walker_id == mason) {
                if (pair_lead_delivering(&walkers[lead]) == 0) {
                    continue;
                }
            } else {
                lead = 0;
                walkers[mason].leading_walker_id = 0;
            }
        }
        position = pair_frontier_index(s, part);
        if (position < best && lead != 0 &&
                w->carrier_stock_index == walkers[lead].carrier_stock_index) {
            best = position;
            best_mason = mason;
            best_lead = lead;
        }
    }
    if (best != start) {
        const int32_t old = w->leading_walker_id;
        walkers[best_mason].leading_walker_id = (int16_t)walker_id;
        w->leading_walker_id = (int16_t)best_mason;
        if (best_lead != 0) {
            walkers[old].leading_walker_id = (int16_t)best_lead;
            walkers[best_lead].leading_walker_id = (int16_t)old;
        }
    }
}

static int32_t ramp_slot(const PharaohPyramidSummaryContext *s, int32_t part)
{
    return pharaoh_pyramid_available_worker_slot(s->buildings, part, (uint32_t)*s->style,
        s->descriptor_counts, s->descriptors);
}

static int32_t ramp_first_position(const PharaohPyramidSummaryContext *s)
{
    const PharaohBuildingTypeRecord *first = &s->buildings[s->frontier_parts[0]];
    return first->pyramid_work_column + first->pyramid_work_row * 6;
}

/* 0x004F04D0: after a leg on the ramp, a pyramid walker snaps to its target
   tile and picks the next ramp position from the size variant's work table
   (60 rows, or 16 for style 5). Mode 1 checks an owned slot, mode 2 stops
   at a free slot. */
void pharaoh_pyramid_walker_walk_on_ramp(
    PharaohPyramidWorkerSelectionContext *c, int32_t walker_id, int32_t mode,
    uint8_t failed_state, uint8_t ready_state)
{
    PharaohMonumentWorkerMotionContext *const m = c->motion;
    PharaohPyramidSummaryContext *const s = c->summary;
    PharaohBuildingTypeRecord *const buildings = s->buildings;
    PharaohWalkerQueryRecord *const w = &m->walkers[walker_id];
    const int32_t building_id = m->building_id_grid[w->destination_grid_offset];
    const PharaohBuildingTypeRecord *const b = &buildings[building_id];
    const PharaohPyramidWorkSelectionEntry *table;
    int32_t rows, row = 0, first_part = 0;

    if (b->building_type != BuildingPyramid) {
        m->walkers[*m->current_walker_id].state = 2;
        return;
    }
    if (pharaoh_monument_worker_advance_travel(m, walker_id, 1) != 1) {
        return;
    }
    if (*s->style == 5) {
        rows = 0x10;
        table = c->mastaba_selection + b->pyramid_size_variant * 0x10;
    } else {
        rows = 0x3c;
        table = c->pyramid_selection + b->pyramid_size_variant * 0x3c;
    }
    pharaoh_walker_detach_from_tile(m->tile_chains, walker_id);
    w->x = w->destination_x;
    w->y = w->destination_y;
    w->grid_offset = w->destination_grid_offset;
    pharaoh_walker_attach_to_tile(m->tile_chains, walker_id);
    if (mode == 1) {
        if (b->pyramid_worker_id_64 == (int16_t)walker_id) {
            if (ramp_slot(s, building_id) != 0) goto ready;
            goto failed;
        }
        for (int32_t i = 0;; ++i) {
            int32_t part;
            if (i >= rows) goto failed;
            part = building_id - b->subtype + table[i].part_offset;
            if (buildings[part].pyramid_worker_id_64 == (int16_t)walker_id &&
                    ramp_slot(s, part) != 0) {
                break;
            }
        }
    }
    if (w->monument_action_120 == 1) {
        pharaoh_pyramid_collect_work_pieces(buildings, building_id - b->subtype,
            (uint32_t)*s->style, s->part_counts, s->mastaba_part_counts,
            s->frontier_parts, s->frontier_count);
        if (*s->frontier_count < 1) goto failed;
        if (w->monument_to_position < ramp_first_position(s)) goto travel;
        goto ready;
    }
    if (mode == 0 || mode == 2) {
        pharaoh_pyramid_collect_work_pieces(buildings, building_id - b->subtype,
            (uint32_t)*s->style, s->part_counts, s->mastaba_part_counts,
            s->frontier_parts, s->frontier_count);
        if (*s->frontier_count < 1) {
            w->action_state = failed_state;
            w->monument_action_120 = 0;
            return;
        }
        first_part = s->frontier_parts[0];
        if (w->monument_to_position >= ramp_first_position(s)) goto ready;
    }
    for (row = 0;; ++row) {
        if (row >= rows) goto failed;
        if (table[row].part_offset == b->subtype &&
                table[row].position == w->monument_to_position) {
            break;
        }
    }
    ++row;
    if (table[row].part_offset >= 0) goto travel;
    if (mode == 1) goto failed;
    if (mode != 0 || w->type != WalkerTypeStoneMason || buildings[first_part].pyramid_work_phase != 1) {
        goto ready;
    }
    w->action_state = StonemasonActionArrivingAtPiece;
    pharaoh_monument_worker_begin_travel(m, walker_id,
        pharaoh_pyramid_next_work_piece(buildings, w->monument_to_building, c->work_segments),
        (uint16_t)w->monument_to_position, 0);
    return;

travel:
    {
        const int32_t part = table[row].part_offset - b->subtype + building_id;
        uint8_t same;
        if (mode == 2 && ramp_slot(s, part) != 0) {
            w->animation_frame = 0;
            return;
        }
        same = (uint8_t)(part == w->monument_to_building);
        pharaoh_monument_worker_begin_travel(m, walker_id, part,
            (uint16_t)table[row].position, 1);
        if (same) {
            w->monument_travel_progress = w->monument_travel_length;
        }
        return;
    }
ready:
    w->monument_action_120 = 4;
    w->action_state = ready_state;
    return;
failed:
    w->action_state = failed_state;
    w->monument_action_120 = 0;
}
