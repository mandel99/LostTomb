#include "pharaoh/monuments/monument_work_spots.h"

#include <stddef.h>

typedef enum WorkSpotKind {
    WORK_SPOT_SUN_TEMPLE,
    WORK_SPOT_LIBRARY,
    WORK_SPOT_CAESAREUM,
    WORK_SPOT_LIGHTHOUSE
} WorkSpotKind;

static int32_t work_stage(const PharaohMonumentWorkSpotContext *context,
    int32_t building_id, WorkSpotKind kind)
{
    PharaohMonumentStageContext *stages = context->stage_context;
    if (kind == WORK_SPOT_LIBRARY) {
        building_id = pharaoh_monument_stage_main_part(stages, building_id);
    }
    return stages->buildings[building_id].stage;
}

static void advance_stage(PharaohMonumentWorkSpotContext *context,
    int32_t building_id, WorkSpotKind kind)
{
    PharaohMonumentStageContext *stages = context->stage_context;
    if (kind == WORK_SPOT_SUN_TEMPLE)
        pharaoh_sun_temple_advance_stage(stages, context->monument_object,
            building_id);
    else if (kind == WORK_SPOT_LIBRARY)
        pharaoh_library_advance_stage(stages, context->monument_object,
            building_id);
    else if (kind == WORK_SPOT_CAESAREUM)
        pharaoh_caesareum_advance_stage(stages, context->monument_object,
            building_id);
    else
        pharaoh_lighthouse_advance_stage(stages, context->monument_object,
            building_id);
}

static void check_stage_done(PharaohMonumentWorkSpotContext *context,
    int32_t building_id, WorkSpotKind kind)
{
    int32_t stage = work_stage(context, building_id, kind);
    int32_t index;
    for (index = 0; index < context->entry_count; ++index) {
        PharaohMonumentWorkEntry *entry = &context->entries[index];
        if (entry->stage == stage && entry->spot->work_remaining > 0) return;
    }
    advance_stage(context, building_id, kind);
}

static void walker_work_tick(PharaohMonumentWorkSpotContext *context,
    int32_t building_id, int32_t walker_id, uint8_t done_action,
    WorkSpotKind kind)
{
    PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
    PharaohMonumentWorkEntry *entry = NULL;
    int32_t stage = work_stage(context, building_id, kind);
    int32_t index = kind == WORK_SPOT_CAESAREUM ? stage : 0;

    walker->is_ghost = 1;
    for (; index < context->entry_count; ++index) {
        PharaohMonumentWorkEntry *candidate = &context->entries[index];
        if (candidate->spot->walker_id == walker_id) {
            if (candidate->stage != stage) goto complete;
            entry = candidate;
            break;
        }
    }
    if (entry == NULL) {
        for (index = 0; index < context->entry_count; ++index) {
            PharaohMonumentWorkEntry *candidate = &context->entries[index];
            if (candidate->spot->walker_id == 0 &&
                candidate->stage == stage &&
                candidate->walker_type == walker->type &&
                candidate->spot->work_remaining > 0) {
                entry = candidate;
                break;
            }
        }
        if (entry == NULL) goto complete;
    }

    if (entry->spot->walker_id == 0) {
        pharaoh_monument_spot_attach_figure(
            (PharaohMonumentSpotAssignment *)(void *)entry->spot,
            context->walkers, walker_id);
        pharaoh_monument_spot_start(entry->spot, 0, context->scripts,
            context->script_count, context->random);
    }
    --entry->spot->work_remaining;
    if (entry->spot->work_remaining >= 1) return;
    check_stage_done(context, building_id, kind);
    if (kind == WORK_SPOT_CAESAREUM)
        context->stage_context->buildings[building_id].tomb_worker_id = 0; /* native DWORD +0x5C */

complete:
    walker->action_state = done_action;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004200F0. */
void pharaoh_sun_temple_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id)
{ check_stage_done(context, building_id, WORK_SPOT_SUN_TEMPLE); }

/* Complete three-callee C translation of Pharaoh.exe 0x00420240. */
void pharaoh_sun_temple_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{ walker_work_tick(context, building_id, walker_id, done_action,
    WORK_SPOT_SUN_TEMPLE); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420770. */
void pharaoh_library_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id)
{ check_stage_done(context, building_id, WORK_SPOT_LIBRARY); }

/* Complete three-callee C translation of Pharaoh.exe 0x004207E0. */
void pharaoh_library_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{ walker_work_tick(context, building_id, walker_id, done_action,
    WORK_SPOT_LIBRARY); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420DC0. */
void pharaoh_caesareum_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id)
{ check_stage_done(context, building_id, WORK_SPOT_CAESAREUM); }

/* Complete three-callee C translation of Pharaoh.exe 0x00420E20. */
void pharaoh_caesareum_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{ walker_work_tick(context, building_id, walker_id, done_action,
    WORK_SPOT_CAESAREUM); }

/* Complete one-callee C translation of Pharaoh.exe 0x004210C0. */
void pharaoh_lighthouse_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id)
{ check_stage_done(context, building_id, WORK_SPOT_LIGHTHOUSE); }

/* Complete three-callee C translation of Pharaoh.exe 0x00421120. */
void pharaoh_lighthouse_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{ walker_work_tick(context, building_id, walker_id, done_action,
    WORK_SPOT_LIGHTHOUSE); }
