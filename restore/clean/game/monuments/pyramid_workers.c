/* Pyramid walker work ticks. */
#include "pharaoh/monuments/pyramid_workers.h"

#include "pharaoh/monuments/pyramid_work_queries.h"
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
    uint32_t flags;
    memcpy(&flags, (const uint8_t *)root + 0x64, sizeof flags);
    flags |= flag;
    memcpy((uint8_t *)root + 0x64, &flags, sizeof flags);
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
