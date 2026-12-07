#include "pharaoh/monuments/abu_simbel_work.h"

#include "pharaoh/core/static_objects.h"

#include <stddef.h>

/* Complete two-callee C translation of Pharaoh.exe 0x00420A90. */
void pharaoh_abu_simbel_check_stage_done(
    PharaohAbuSimbelWorkContext *context, int32_t building_id,
    int32_t descriptor_index)
{
    PharaohMonumentStageContext *stages = context->stage_context;
    int32_t main_id = pharaoh_monument_stage_main_part(stages, building_id);
    int32_t stage = stages->buildings[main_id].city_slot;
    int32_t index;

    pharaoh_native_noop_00401d30((void *)(uintptr_t)building_id,
        (void *)(uintptr_t)descriptor_index);
    for (index = 0; index < PHARAOH_ABU_SIMBEL_WORK_SPOT_COUNT; ++index) {
        const PharaohAbuSimbelWorkEntry *entry = &context->entries[index];
        if (entry->stage == stage && entry->spot->work_remaining > 0) return;
    }
    pharaoh_abu_simbel_advance_stage(stages, context->monument_object,
        building_id);
}

/* Complete three-callee C translation of Pharaoh.exe 0x00420B10. */
void pharaoh_abu_simbel_walker_work_tick_spot(
    PharaohAbuSimbelWorkContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{
    PharaohMonumentStageContext *stages = context->stage_context;
    PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
    int32_t main_id = pharaoh_monument_stage_main_part(stages, building_id);
    int32_t stage = stages->buildings[main_id].city_slot;
    PharaohAbuSimbelWorkEntry *entry = NULL;
    int32_t index;

    walker->is_ghost = 1;
    for (index = 0; index < PHARAOH_ABU_SIMBEL_WORK_SPOT_COUNT; ++index) {
        PharaohAbuSimbelWorkEntry *candidate = &context->entries[index];
        if (candidate->spot->walker_id == walker_id &&
            candidate->stage == stage &&
            candidate->spot->work_remaining > 0) {
            entry = candidate;
            break;
        }
    }
    if (entry == NULL) {
        for (index = 0; index < PHARAOH_ABU_SIMBEL_WORK_SPOT_COUNT; ++index) {
            PharaohAbuSimbelWorkEntry *candidate = &context->entries[index];
            if (candidate->spot->walker_id == 0 &&
                candidate->stage == stage &&
                candidate->walker_type == walker->type &&
                candidate->spot->work_remaining > 0) {
                entry = candidate;
                break;
            }
        }
        if (entry == NULL) {
            walker->action_state = done_action;
            return;
        }
    }

    if (entry->spot->walker_id == 0) {
        pharaoh_monument_spot_attach_figure(
            (PharaohMonumentSpotAssignment *)(void *)entry->spot,
            context->walkers, walker_id);
        pharaoh_monument_spot_start(entry->spot, 0, context->scripts,
            context->script_count, context->random);
    }
    --entry->spot->work_remaining;
    if (entry->spot->work_remaining < 1) {
        pharaoh_abu_simbel_check_stage_done(context, building_id, index);
        walker->action_state = done_action;
        entry->spot->mode = 3;
    }
}

/* Complete direct wrapper translation of Pharaoh.exe 0x00401F50. */
void pharaoh_abu_simbel_walker_work_tick(
    PharaohAbuSimbelWorkContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action)
{
    pharaoh_abu_simbel_walker_work_tick_spot(context, building_id,
        walker_id, done_action);
}
