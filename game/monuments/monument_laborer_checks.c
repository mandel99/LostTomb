/* Abu Simbel and royal-tomb laborer checks and tomb artisan task finders. */
#include "pharaoh/monuments/monument_laborer_checks.h"
#include "pharaoh/walker/walker_action_ids.h"

#include <string.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/walker_state_ids.h"

enum {
    STATE_IN_USE = 1,
    ABU_SIMBEL = 0xe6,
    RECORDS = 4000,
    WALKER_TYPE_4F = 0x4f,
    WALKER_TYPE_51 = 0x51,
    WALKER_TYPE_6C = 0x6c,
    WALKER_LABORER = 0x55,
    RESOURCE_22 = 0x22,
    FETCH_LIMIT = 400,
    SPOT_COST = 100
};

static int32_t tomb_points(const PharaohBuildingTypeRecord *b)
{
    return b->royal_tomb_stock; /* the tomb root's remaining work points */
}

static void set_tomb_points(PharaohBuildingTypeRecord *b, int32_t v)
{
    b->royal_tomb_stock = v;
}

static void send_to(PharaohWalkerQueryRecord *w, const PharaohBuildingTypeRecord *target)
{
    w->destination_x = target->road_access_x;
    w->destination_y = target->road_access_y;
    w->destination_grid_offset = target->grid_offset;
    w->roam_length = 0;
    w->wait_ticks = 0;
}

/* 0x00401D40 (thiscall on the Abu Simbel object). AL is the logical result. */
uint8_t pharaoh_abu_simbel_check_worker_assignment(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign, uint8_t mode)
{
    PharaohMonumentJobObject *o = c->abu_simbel;
    const int32_t root_id = building_id - c->buildings[building_id].subtype;
    PharaohBuildingTypeRecord *root = &c->buildings[root_id];
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const int32_t stage = o->stage_by_part[root->subtype * 13];

    if (stage < 0 || stage > 11 || o->blocked(o->self, building_id) != 0) {
        return 0;
    }
    if (pharaoh_abu_simbel_find_work_for_walker(c->abu_simbel_assignments, c->buildings,
            c->walkers, building_id, walker_id) == 0) {
        return 0;
    }
    if (assign == 0) {
        return 1;
    }
    if (w->type == WALKER_TYPE_4F) {
        if (mode != 0) {
            w->action_state = CarpenterActionWorking;
        } else {
            w->action_state = CarpenterActionGoingToSite;
            send_to(w, root);
        }
        w->entertainment_building_id = (int16_t)root_id;  /* walker +0x5E */
        root->monument_worker_id = walker_id;
        w->wait_ticks = 0;
    } else if (w->type == WALKER_TYPE_51) {
        root->monument_worker_id = walker_id;
        w->action_state = StonemasonActionGoingToSite;
        w->entertainment_building_id = (int16_t)root_id;
        send_to(w, root);
    }
    return 1;
}

/* Native 0x00401EB0, Abu Simbel's vtable slot 11: the assignment check of
   0x00401D40 in mode 0. */
uint8_t pharaoh_abu_simbel_check_work_for_walker(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign)
{
    return pharaoh_abu_simbel_check_worker_assignment(c, building_id,
        walker_id, assign, 0);
}

/* 0x00401ED0 */
int32_t pharaoh_abu_simbel_find_building_for_walker(PharaohMonumentLaborerContext *c,
    int32_t walker_id, uint8_t mode)
{
    int32_t found = 0;

    for (int32_t id = 1; id < RECORDS && found == 0; ++id) {
        const PharaohBuildingTypeRecord *b = &c->buildings[id];
        if (b->state == STATE_IN_USE && b->building_type == ABU_SIMBEL &&
                pharaoh_abu_simbel_check_worker_assignment(c, id, walker_id, 1, mode) != 0) {
            found = id;
        }
    }
    return found;
}

/* 0x00401F30 */
int32_t pharaoh_abu_simbel_find_work_for_laborer(PharaohMonumentLaborerContext *c, int32_t walker_id)
{
    return pharaoh_abu_simbel_find_building_for_walker(c, walker_id, 0);
}

/* 0x00547C10 (thiscall on a royal-tomb object): laborers first fetch resource
   0x22 for the root part, otherwise any worker takes a free tomb work spot. */
uint8_t pharaoh_royal_tomb_check_work_for_walker(PharaohMonumentLaborerContext *c,
    PharaohMonumentJobObject *tomb, int32_t building_id, int32_t walker_id, uint8_t assign)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const uint8_t laborer = w->type == WALKER_LABORER;
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];

    if (tomb->blocked(tomb->self, building_id) != 0) {
        return 0;
    }
    if (laborer && b->subtype == 0 && *tomb->fetch_flag == 0 && tomb_points(b) < FETCH_LIMIT) {
        const int32_t source = pharaoh_storage_find_source(c->storage, building_id, RESOURCE_22, 1);
        if (source == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        w->carrier_stock_index = RESOURCE_22;                 /* +0x7A */
        w->destination_payload_074 = 0;
        w->entertainment_building_id = (int16_t)source;       /* +0x5E */
        w->leading_walker_id = (int16_t)walker_id;            /* +0x68 */
        w->related_building_id_5c = (int16_t)building_id;
        w->action_state = LaborerActionGoingToStorage;
        w->wait_ticks = 0;
        w->destination_x = (int16_t)*c->storage->result_x;
        w->destination_y = (int16_t)*c->storage->result_y;
        w->destination_grid_offset = c->buildings[source].grid_offset;
        w->roam_length = 0;
        *tomb->fetch_flag = 1;
        return 1;
    }
    {
        const int32_t root_id = building_id - b->subtype;
        PharaohBuildingTypeRecord *root = &c->buildings[root_id];
        int32_t spot;

        if (tomb_points(root) < SPOT_COST) {
            return 0;
        }
        spot = pharaoh_royal_tomb_part_find_spot((const PharaohRoyalTombLaborerRecord *)(const void *)c->buildings,
            c->walkers, tomb->entries, building_id, walker_id);
        if (spot == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        if (w->type == WALKER_TYPE_51 || w->type == WALKER_TYPE_6C) {
            w->action_state = StonemasonActionGoingToSite; /* TombArtisanActionGoingToTomb */
        }
        set_tomb_points(root, tomb_points(root) - SPOT_COST);
        c->buildings[spot].monument_worker_id = walker_id;
        send_to(w, &c->buildings[spot]);
        return 1;
    }
}

/* 0x00559110 */
uint8_t pharaoh_royal_tomb_check_work(PharaohMonumentLaborerContext *c,
    PharaohMonumentJobObject *tomb, int32_t building_id, int32_t walker_id, uint8_t assign)
{
    return pharaoh_royal_tomb_check_work_for_walker(c, tomb, building_id, walker_id, assign);
}

static PharaohMonumentJobObject *tomb_for(PharaohMonumentLaborerContext *c, int16_t type)
{
    switch (type) {
    case 0xe5: return c->tombs[0];
    case 0xea: return c->tombs[1];
    case 0xeb: return c->tombs[2];
    case 0xec: return c->tombs[3];
    default: return NULL;
    }
}

static int32_t find_tomb_task(PharaohMonumentLaborerContext *c, int32_t walker_id, int32_t stage)
{
    int32_t found = 0;

    for (int32_t id = 1; id < RECORDS && found == 0; ++id) {
        const PharaohBuildingTypeRecord *b = &c->buildings[id];
        PharaohMonumentJobObject *tomb;
        int32_t b_stage;

        if (b->state != STATE_IN_USE || (tomb = tomb_for(c, b->building_type)) == NULL) {
            continue;
        }
        b_stage = b->royal_tomb_progress;
        if (b_stage == stage && pharaoh_royal_tomb_check_work(c, tomb, id, walker_id, 1) != 0) {
            found = id;
        }
    }
    return found;
}

/* 0x004BC2E0: royal-tomb stage 2 (painting). */
int32_t pharaoh_tomb_artisan_find_paint_task(PharaohMonumentLaborerContext *c, int32_t walker_id)
{
    return find_tomb_task(c, walker_id, 2);
}

/* 0x004BC3B0: royal-tomb stage 3 (lamps). */
int32_t pharaoh_tomb_artisan_find_lamp_task(PharaohMonumentLaborerContext *c, int32_t walker_id)
{
    return find_tomb_task(c, walker_id, 3);
}

enum {
    MAUSOLEUM = 0xde,
    RESOURCE_1E = 0x1e,
    MAUSOLEUM_DONE = 0xffff
};


static void mausoleum_send(PharaohMonumentLaborerContext *c, PharaohBuildingTypeRecord *b,
    PharaohWalkerQueryRecord *w, int32_t walker_id, uint8_t action)
{
    w->action_state = action;
    b->monument_worker_id = walker_id;
    w->destination_x = b->road_access_x;
    w->destination_y = b->road_access_y;
    w->destination_grid_offset = b->grid_offset;
    w->roam_length = 0;
    (void)c;
}

/* 0x004E05F0. Flags come from the root's DWORD +0x64 and the part descriptor
   0x005E2AE4 (13 DWORDs per part, indexed by the building's own part number). */
uint8_t pharaoh_mausoleum_check_work_for_walker(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign)
{
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const uint8_t is_u = w->type == WALKER_LABORER;
    const uint8_t is_o = w->type == WALKER_TYPE_4F;
    const uint8_t is_q = w->type == WALKER_TYPE_51;
    const int32_t root = building_id - b->subtype;
    const uint32_t bits = c->buildings[root].complex_progress_flags;
    const uint8_t bit0 = (uint8_t)(bits & 1u), bit1 = (uint8_t)((bits >> 1) & 1u);
    const uint8_t bit2 = (uint8_t)((bits >> 2) & 1u);
    uint32_t desc, mask;
    int32_t target = 0;

    if (b->subtype == 0 && bit1 != 0) {
        for (int32_t k = 0; k < 4; ++k) {
            PharaohBuildingTypeRecord *part = &c->buildings[building_id + k];
            if (part->monument_stage < MAUSOLEUM_DONE) {
                part->monument_stage = MAUSOLEUM_DONE;
                pharaoh_mausoleum_update_map(c->mausoleum_images, building_id + k);
            }
        }
    }
    if (is_o && ((bits & 0xf0u) == 0xf0u || bit0 == 0)) {
        return 0;
    }
    desc = c->mausoleum_parts[b->subtype * 13];
    switch (desc & 0xffu) {
    case 0: case 1: case 2: case 3: case 0xb: case 0xd:
        return 0;
    default:
        break;
    }
    mask = desc & 0xf00u;
    if (mask == 0 || b->monument_stage < 1 || bit1 != 0) {
        goto final_check;
    }
    {
        uint32_t flag;
        int32_t offset;
        switch (mask) {
        case 0x100: flag = 0x10; offset = 0; break;
        case 0x200: flag = 0x20; offset = 1; break;
        case 0x400: flag = 0x40; offset = 2; break;
        case 0x800: flag = 0x80; offset = 3; break;
        default: return 0;
        }
        if ((bits & flag) != 0) {
            if (is_o) {
                return 0;
            }
        } else if (is_q && bit0 != 0) {
            return 0;
        }
        target = root + offset;
    }
    if (is_u) {
        const int32_t carrier = (int32_t)b->monument_worker_id;
        PharaohWalkerQueryRecord *q;
        int32_t lead;

        if (pharaoh_mausoleum_monument_worker_active(c->buildings, c->walkers, building_id) == 0) {
            return 0;
        }
        q = &c->walkers[carrier];
        if (q->type != WALKER_TYPE_51 || q->action_state != StonemasonActionWaiting) {
            return 0;
        }
        lead = q->leading_walker_id;
        if (lead != 0) {
            const PharaohWalkerQueryRecord *l = &c->walkers[lead];
            const uint8_t a = l->action_state;
            if (l->state != WalkerStateUnused && l->type == WALKER_LABORER &&
                    (a == 6 || a == 7 || a == 15 || a == 16 || a == 26) &&
                    l->leading_walker_id == carrier) {
                goto final_check;
            }
            q->leading_walker_id = 0;
        }
        if (assign != 0) {
            const int32_t source = pharaoh_storage_find_source(c->storage, building_id, RESOURCE_1E, 1);
            if (source == 0) {
                w->state = 2;
                return 1;
            }
            w->carrier_stock_index = RESOURCE_1E;
            w->destination_payload_074 = 0;
            w->entertainment_building_id = (int16_t)source;
            w->leading_walker_id = (int16_t)carrier;
            w->action_state = LaborerActionGoingToStorage;
            w->wait_ticks = 0;
            w->destination_x = (int16_t)*c->storage->result_x;
            w->destination_y = (int16_t)*c->storage->result_y;
            q->leading_walker_id = (int16_t)walker_id;
        }
        return 1;
    }
    if (is_q) {
        const int32_t v = c->buildings[target].monument_stage;
        uint32_t low, high;
        switch (desc & 0xf000u) {
        case 0x1000: low = 0x03; high = 0x0300; break;
        case 0x2000: low = 0x0c; high = 0x0c00; break;
        case 0x4000: low = 0x30; high = 0x3000; break;
        case 0x8000: low = 0xc0; high = 0xc000; break;
        default: return 0;
        }
        if (((uint32_t)v & low) == low) {
            if (((uint32_t)v & high) == high || bit0 == 0) {
                return 0;
            }
        }
    } else if (!is_o) {
        return 0;
    }
    if (pharaoh_mausoleum_monument_worker_active(c->buildings, c->walkers, building_id) != 0) {
        return 0;
    }
    if (assign != 0) {
        mausoleum_send(c, b, w, walker_id, 9);
    }
    return 1;

final_check:
    if (!is_u) {
        return 0;
    }
    {
        const int32_t v = b->monument_stage;
        if (v == 2 || (v == 1 && (bit2 == 0 || bit1 == 0))) {
            return 0;
        }
    }
    if (pharaoh_mausoleum_monument_worker_active(c->buildings, c->walkers, building_id) != 0) {
        return 0;
    }
    if (assign != 0) {
        mausoleum_send(c, b, w, walker_id, 0x1b);
    }
    return 1;
}

/* 0x004E0C00 */
int32_t pharaoh_mausoleum_find_work_for_walker(PharaohMonumentLaborerContext *c, int32_t walker_id)
{
    for (int32_t id = 1; id < RECORDS; ++id) {
        const PharaohBuildingTypeRecord *b = &c->buildings[id];
        if (b->state == STATE_IN_USE && b->building_type == MAUSOLEUM &&
                pharaoh_mausoleum_check_work_for_walker(c, id, walker_id, 1) != 0) {
            return id;
        }
    }
    return 0;
}

#include "pharaoh/monuments/laborer_job_finders.h"

enum {
    SUN_TEMPLE = 0xd5,
    ACTION_FETCH = 0x0f,
    ACTION_BUILD = 0x18
};

/* Destination of a monument worker; `wait` also clears the wait ticks. */
static void sun_send(PharaohBuildingTypeRecord *b, PharaohWalkerQueryRecord *w, int32_t walker_id,
    uint8_t action, int wait)
{
    w->action_state = action;
    b->monument_worker_id = walker_id;
    w->destination_x = b->road_access_x;
    w->destination_y = b->road_access_y;
    w->destination_grid_offset = b->grid_offset;
    w->roam_length = 0;
    if (wait) {
        w->wait_ticks = 0;
    }
}

static uint8_t sun_active(PharaohMonumentLaborerContext *c, int32_t building_id)
{
    return pharaoh_sun_temple_monument_worker_active(c->buildings, c->walkers, building_id);
}

/* Laborer fetch of resource 0x1E paired with the part's current carrier. */
static uint8_t sun_fetch(PharaohMonumentLaborerContext *c, int32_t building_id, int32_t walker_id,
    uint8_t assign, uint8_t terrain_usage)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const int32_t carrier = (int32_t)c->buildings[building_id].monument_worker_id;
    PharaohWalkerQueryRecord *q;
    int32_t lead, source;

    if (sun_active(c, building_id) == 0) {
        return 0;
    }
    q = &c->walkers[carrier];
    lead = q->leading_walker_id;
    if (lead != 0) {
        const PharaohWalkerQueryRecord *l = &c->walkers[lead];
        const uint8_t a = l->action_state;
        if (l->state != WalkerStateUnused && l->type == WALKER_LABORER &&
                (a == 6 || a == 7 || a == 15 || a == 16 || a == 23) && l->leading_walker_id == carrier) {
            return 0;
        }
        q->leading_walker_id = 0;
    }
    if (assign == 0) {
        return 1;
    }
    source = pharaoh_storage_find_source(c->storage, building_id, RESOURCE_1E, 1);
    if (source == 0) {
        w->state = 2;
        return 1;
    }
    w->carrier_stock_index = RESOURCE_1E;
    w->destination_payload_074 = 0;
    w->entertainment_building_id = (int16_t)source;
    w->leading_walker_id = (int16_t)carrier;
    w->action_state = ACTION_FETCH;
    w->wait_ticks = 0;
    w->destination_x = (int16_t)*c->storage->result_x;
    w->destination_y = (int16_t)*c->storage->result_y;
    if (terrain_usage != 0) {
        w->terrain_usage = terrain_usage;
    }
    q->leading_walker_id = (int16_t)walker_id;
    return 1;
}

/* Shared rule of descriptor cases 1..7 and 12 once the phase flag is set. */
static uint8_t sun_carrier_or_fetch(PharaohMonumentLaborerContext *c, PharaohBuildingTypeRecord *b,
    int32_t building_id, int32_t walker_id, uint8_t assign, uint8_t is_u, uint8_t terrain_usage)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];

    if (!is_u) {
        if (sun_active(c, building_id) != 0 || w->type != WALKER_TYPE_51) {
            return 0;
        }
        if (assign != 0) {
            sun_send(b, w, walker_id, 9, 0);
        }
        return 1;
    }
    return sun_fetch(c, building_id, walker_id, assign, terrain_usage);
}

static uint8_t sun_start(PharaohMonumentLaborerContext *c, PharaohBuildingTypeRecord *b,
    int32_t building_id, int32_t walker_id, uint8_t assign, uint8_t is_u)
{
    if (b->monument_stage != 0 || !is_u || sun_active(c, building_id) != 0) {
        return 0;
    }
    if (assign != 0) {
        sun_send(b, &c->walkers[walker_id], walker_id, ACTION_BUILD, 0);
    }
    return 1;
}

/* 0x005421D0: descriptor 0x00601DE4 (by the building's part number) selects the
   rule; root DWORD +0x64 bits 0..4 gate the build phases. */
uint8_t pharaoh_sun_temple_check_work_for_walker(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign)
{
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const uint8_t is_u = w->type == WALKER_LABORER;
    const uint32_t bits = c->buildings[building_id - b->subtype].complex_progress_flags;
    const int32_t phase = b->monument_stage;
    const uint32_t kind = c->sun_temple_parts[b->subtype * 13];

    switch (kind) {
    case 0:
        if (sun_active(c, building_id) != 0 ||
                pharaoh_sun_temple_find_work_for_walker(c->sun_temple_assignments, c->buildings,
                    c->walkers, building_id, walker_id) == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        if (w->type == WALKER_TYPE_4F) {
            w->action_state = CarpenterActionWorking;
        } else if (w->type == WALKER_TYPE_51) {
            w->action_state = StonemasonActionWorking;
        }
        sun_send(b, w, walker_id, w->action_state, 1);
        return 1;
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: {
        const uint32_t flag = kind == 1 ? (bits & 1u) : ((bits >> 2) & 1u);
        if (flag == 0 || phase == 0) {
            return sun_start(c, b, building_id, walker_id, assign, is_u);
        }
        if (phase != 1) {
            return 0;
        }
        return sun_carrier_or_fetch(c, b, building_id, walker_id, assign, is_u, 0);
    }
    case 8: case 9: case 10: case 11:
        if (!is_u || sun_active(c, building_id) != 0) {
            return 0;
        }
        if (((bits >> 1) & 1u) == 0) {
            if (phase != 0) {
                return 0;
            }
        } else if ((bits & 1u) == 0 || phase != 1) {
            return 0;
        }
        if (assign != 0) {
            sun_send(b, w, walker_id, ACTION_BUILD, 0);
        }
        return 1;
    case 12:
        if (((bits >> 4) & 1u) == 0 || ((bits >> 3) & 1u) == 0 || phase == 0) {
            return sun_start(c, b, building_id, walker_id, assign, is_u);
        }
        if (phase != 1 && phase != 2 && phase != 3) {
            return 0;
        }
        return sun_carrier_or_fetch(c, b, building_id, walker_id, assign, is_u, 3);
    default:
        return 0;
    }
}

/* 0x00542A80 */
int32_t pharaoh_sun_temple_find_work_for_laborer(PharaohMonumentLaborerContext *c, int32_t walker_id)
{
    for (int32_t id = 1; id < RECORDS; ++id) {
        const PharaohBuildingTypeRecord *b = &c->buildings[id];
        if (b->state == STATE_IN_USE && b->building_type == SUN_TEMPLE &&
                pharaoh_sun_temple_check_work_for_walker(c, id, walker_id, 1) != 0) {
            return id;
        }
    }
    return 0;
}

/* 0x004BC140: first monument job in native order. */
int32_t pharaoh_laborer_find_monument_job(PharaohLaborerDispatchContext *c, int32_t x, int32_t y,
    int32_t walker_id)
{
    PharaohMonumentLaborerContext *m = c->monuments;
    int16_t sphinx_stage;
    int32_t found;

    /* The native returns EAX of the last finder it called: the first nonzero
       result, or the mausoleum finder's result. */
    found = pharaoh_laborer_find_pyramid_ramp_job(c->jobs, walker_id);
    if (found != 0) return found;
    sphinx_stage = ((const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player)->sphinx_stage;
    found = pharaoh_sphinx_find_work_for_walker(c->sphinx_entries, sphinx_stage, m->buildings,
        m->walkers, walker_id);
    if (found != 0) return found;
    found = pharaoh_laborer_find_obelisk_job(c->jobs, walker_id);
    if (found != 0) return found;
    found = pharaoh_caesareum_find_building_for_walker(c->caesareum, m->buildings, x, y, walker_id,
        c->caesareum_check);
    if (found != 0) return found;
    found = pharaoh_lighthouse_find_building_for_walker(c->lighthouse, m->buildings, x, y, walker_id,
        c->lighthouse_check);
    if (found != 0) return found;
    found = pharaoh_sun_temple_find_work_for_laborer(m, walker_id);
    if (found != 0) return found;
    found = pharaoh_library_find_building_for_walker(c->library, m->buildings, x, y, walker_id,
        c->library_check);
    if (found != 0) return found;
    found = pharaoh_abu_simbel_find_work_for_laborer(m, walker_id);
    if (found != 0) return found;
    return pharaoh_mausoleum_find_work_for_walker(m, walker_id);
}
