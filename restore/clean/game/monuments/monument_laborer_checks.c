/* Abu Simbel and royal-tomb laborer checks and tomb artisan task finders. */
#include "pharaoh/monuments/monument_laborer_checks.h"

#include <string.h>

enum {
    STATE_IN_USE = 1,
    ABU_SIMBEL = 0xe6,
    RECORDS = 4000,
    WALKER_TYPE_4F = 0x4f,
    WALKER_TYPE_51 = 0x51,
    WALKER_TYPE_6C = 0x6c,
    WALKER_LABORER = 0x55,
    RESOURCE_22 = 0x22,
    TOMB_WORK_POINTS = 0x98,     /* DWORD on the tomb root */
    FETCH_LIMIT = 400,
    SPOT_COST = 100
};

static int32_t tomb_points(const PharaohBuildingTypeRecord *b)
{
    int32_t v;
    memcpy(&v, (const uint8_t *)b + TOMB_WORK_POINTS, sizeof v);
    return v;
}

static void set_tomb_points(PharaohBuildingTypeRecord *b, int32_t v)
{
    memcpy((uint8_t *)b + TOMB_WORK_POINTS, &v, sizeof v);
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
            w->action_state = 10;
        } else {
            w->action_state = 9;
            send_to(w, root);
        }
        w->entertainment_building_id = (int16_t)root_id;  /* walker +0x5E */
        root->monument_worker_id = walker_id;
        w->wait_ticks = 0;
    } else if (w->type == WALKER_TYPE_51) {
        root->monument_worker_id = walker_id;
        w->action_state = 9;
        w->entertainment_building_id = (int16_t)root_id;
        send_to(w, root);
    }
    return 1;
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
        w->action_state = 0x0f;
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
            w->action_state = 9;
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
        memcpy(&b_stage, (const uint8_t *)b + 0x60, sizeof b_stage);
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
