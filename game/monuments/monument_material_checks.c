/* Library, caesareum and lighthouse work checks for laborers and workers. */
#include "pharaoh/monuments/monument_laborer_checks.h"
#include "pharaoh/walker/walker_state_ids.h"

enum {
    WALKER_LABORER = 0x55,
    WALKER_CARRIER = 0x51,
    WALKER_TYPE_4F = 0x4f,
    CARRIER_WAITING = 0x0a,
    ACTION_FETCH = 0x0f,
    ACTION_WORK = 0x09,
    ACTION_LIBRARY_PREPARE = 0x20,
    WALKER_DEAD = 2,
    PART_KINDS = 13,         /* DWORDs per part at self + 0x58 */
    LIBRARY_KIND_LIMIT = 0x18,
    LIBRARY_PREPARED = 2,
    LIBRARY_BUILDING = 3,
    RESOURCE_23 = 0x23,
    RESOURCE_1D = 0x1d,
    RESOURCE_1A = 0x1a
};

static int32_t part_kind(const PharaohMonumentJobObject *job, int32_t part)
{
    return job->stage_by_part[part * PART_KINDS];
}

/* The laborer's carrier partner must wait (action 0x0A) and must not already
   lead a laborer that is busy with it; a stale lead link is cleared. */
static uint8_t carrier_ready(PharaohMonumentLaborerContext *c, int32_t partner,
    uint8_t busy_action)
{
    PharaohWalkerQueryRecord *p = &c->walkers[partner];
    const int32_t lead = p->leading_walker_id;

    if (p->type != WALKER_CARRIER || p->action_state != CARRIER_WAITING) {
        return 0;
    }
    if (lead != 0) {
        const PharaohWalkerQueryRecord *l = &c->walkers[lead];
        const uint8_t a = l->action_state;
        if (l->state != WalkerStateUnused && l->type == WALKER_LABORER &&
                (a == 6 || a == 7 || a == 0x0f || a == 0x10 || a == busy_action) &&
                l->leading_walker_id == partner) {
            return 0;
        }
        p->leading_walker_id = 0;
    }
    return 1;
}

/* Send the laborer to the nearest storage holding `resource` for its partner;
   without a source the laborer is removed. Both outcomes report success. */
static uint8_t fetch_material(PharaohMonumentLaborerContext *c, int32_t building_id,
    int32_t walker_id, int32_t partner, int32_t resource)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    const int32_t source = pharaoh_storage_find_source(c->storage, building_id, resource, 1);

    if (source == 0) {
        w->state = WALKER_DEAD;
        return 1;
    }
    w->carrier_stock_index = (uint8_t)resource;
    w->destination_payload_074 = 0;
    w->entertainment_building_id = (int16_t)source;
    w->leading_walker_id = (int16_t)partner;
    w->action_state = ACTION_FETCH;
    w->wait_ticks = 0;
    w->destination_x = (int16_t)*c->storage->result_x;
    w->destination_y = (int16_t)*c->storage->result_y;
    c->walkers[partner].leading_walker_id = (int16_t)walker_id;
    return 1;
}

static void send_worker(PharaohWalkerQueryRecord *w, PharaohBuildingTypeRecord *site,
    int32_t walker_id)
{
    if (w->type == WALKER_TYPE_4F || w->type == WALKER_CARRIER) {
        w->action_state = ACTION_WORK;
    }
    site->monument_worker_id = walker_id;
    w->destination_x = site->road_access_x;
    w->destination_y = site->road_access_y;
    w->destination_grid_offset = site->grid_offset;
    w->roam_length = 0;
    w->wait_ticks = 0;
}

/* 0x0040ED70 */
uint8_t pharaoh_library_check_work_for_walker(void *object, int32_t building_id,
    int32_t walker_id, uint8_t assign)
{
    const PharaohMonumentCheckObject *o = object;
    PharaohMonumentLaborerContext *c = o->c;
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    int32_t target_id = building_id;
    PharaohBuildingTypeRecord *t;
    int32_t kind;

    if (b->monument_stage >= LIBRARY_BUILDING) {
        target_id = building_id - b->subtype;
    }
    t = &c->buildings[target_id];
    kind = part_kind(o->job, t->subtype);
    if (kind < 0 || kind > LIBRARY_KIND_LIMIT) {
        return 0;
    }
    if (w->type == WALKER_LABORER) {
        if (t->monument_stage < LIBRARY_PREPARED) {
            if (t->monument_worker_id != 0) {
                return 0;
            }
            if (assign != 0) {
                t->monument_worker_id = walker_id;
                w->action_state = ACTION_LIBRARY_PREPARE;
                w->entertainment_building_id = (int16_t)target_id;
                w->destination_x = b->road_access_x;
                w->destination_y = b->road_access_y;
                w->destination_grid_offset = b->grid_offset;
                w->wait_ticks = 0;
                w->roam_length = 0;
            }
            return 1;
        }
        if (t->monument_stage < LIBRARY_BUILDING ||
                o->job->blocked(o->job->self, building_id) == 0) {
            return 0;
        }
        {
            const int32_t partner = t->monument_worker_id;
            const int32_t stage = t->monument_stage;
            if (carrier_ready(c, partner, 0x1f) == 0) {
                return 0;
            }
            if (assign == 0) {
                return 1;
            }
            /* Stages 0x10..0x13 take resource 0x1D, all others 0x23. */
            return fetch_material(c, building_id, walker_id, partner,
                stage >= 0x10 && stage < 0x14 ? RESOURCE_1D : RESOURCE_23);
        }
    }
    if (o->job->blocked(o->job->self, building_id) != 0 ||
            t->monument_stage < LIBRARY_BUILDING ||
            pharaoh_library_find_work_for_walker(o->assignments, c->buildings, c->walkers,
                building_id, walker_id) == 0) {
        return 0;
    }
    if (assign != 0) {
        /* Native stores the target id plus 15 as the destination building. */
        w->entertainment_building_id = (int16_t)(target_id + 0x0f);
        send_worker(w, t, walker_id);
    }
    return 1;
}

/* Shared body of 0x004176A0 and 0x004E6C10: part kind 0 only, the partner is
   the worker of `building_id`, and other walkers take the found work site.
   The caesareum reads its root stage only when it fetches material: stage
   0x12 fetches resource 0x1A, all others (and the lighthouse) 0x23. */
static uint8_t check_part_work(const PharaohMonumentCheckObject *o, int32_t building_id,
    int32_t walker_id, uint8_t assign, uint8_t busy_action, uint8_t root_stage_resource,
    int32_t (*find_work)(const PharaohMonumentWorkAssignment *,
        const PharaohBuildingTypeRecord *, const PharaohWalkerQueryRecord *, int32_t, int32_t))
{
    PharaohMonumentLaborerContext *c = o->c;
    const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];

    if (part_kind(o->job, b->subtype) != 0) {
        return 0;
    }
    if (w->type == WALKER_LABORER) {
        const int32_t partner = b->monument_worker_id;
        if (o->job->blocked(o->job->self, building_id) == 0 ||
                carrier_ready(c, partner, busy_action) == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        return fetch_material(c, building_id, walker_id, partner,
            root_stage_resource != 0 &&
            c->buildings[building_id - b->subtype].monument_stage == 0x12 ?
            RESOURCE_1A : RESOURCE_23);
    }
    if (o->job->blocked(o->job->self, building_id) != 0) {
        return 0;
    }
    {
        const int32_t site = find_work(o->assignments, c->buildings, c->walkers,
            building_id, walker_id);
        if (site == 0) {
            return 0;
        }
        if (assign != 0) {
            send_worker(w, &c->buildings[site], walker_id);
        }
    }
    return 1;
}

/* 0x004176A0: root stage 0x12 fetches resource 0x1A, all others 0x23. */
uint8_t pharaoh_caesareum_check_work_for_walker(void *object, int32_t building_id,
    int32_t walker_id, uint8_t assign)
{
    return check_part_work(object, building_id, walker_id, assign, 0x22, 1,
        pharaoh_caesareum_find_work_for_walker);
}

/* 0x004E6C10 */
uint8_t pharaoh_lighthouse_check_work_for_walker(void *object, int32_t building_id,
    int32_t walker_id, uint8_t assign)
{
    return check_part_work(object, building_id, walker_id, assign, 0x23, 0,
        pharaoh_lighthouse_find_work_for_walker);
}
