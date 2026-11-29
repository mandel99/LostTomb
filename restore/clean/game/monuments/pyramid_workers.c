/* Pyramid walker work ticks. */
#include "pharaoh/monuments/pyramid_workers.h"

#include "pharaoh/monuments/pyramid_work_queries.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/monuments/stages.h"

_Static_assert(offsetof(PharaohWalkerQueryRecord, x) == 0x14 &&
    offsetof(PharaohWalkerQueryRecord, grid_offset) == 0x20 &&
    offsetof(PharaohWalkerQueryRecord, destination_x) == 0x24 &&
    offsetof(PharaohWalkerQueryRecord, wait_ticks) == 0x36 &&
    offsetof(PharaohWalkerQueryRecord, monument_to_building) == 0x4e &&
    offsetof(PharaohWalkerQueryRecord, monument_to_position) == 0x50,
    "native monument worker motion fields");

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
