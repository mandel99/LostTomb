#include "pharaoh/monuments/sphinx_work.h"

#include <stddef.h>

/* Complete one-callee C translation of Pharaoh.exe 0x0053D820. */
void pharaoh_sphinx_advance_stage(PharaohSphinxWorkContext *context)
{
    int16_t stage = *context->stage;

    if (stage != 0 && stage < 16) {
        stage = (int16_t)(stage + 1);
        *context->stage = stage;
        pharaoh_sphinx_load_stage_libraries(context->sprite_libraries, stage,
            context->stage_library_names, context->fixed_library_name);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004200B0. */
void pharaoh_sphinx_check_stage_done(PharaohSphinxWorkContext *context)
{
    int32_t index;
    int32_t stage = *context->stage;

    for (index = 0; index < PHARAOH_SPHINX_WORK_SPOT_COUNT; ++index) {
        const PharaohSphinxWorkEntry *entry = &context->entries[index];
        if (entry->stage == stage && entry->spot->work_remaining > 0) return;
    }
    pharaoh_sphinx_advance_stage(context);
}

/* Complete three-callee C translation of Pharaoh.exe 0x00420130.  The native
   first scalar argument is unused and is intentionally absent here. */
void pharaoh_sphinx_walker_work_tick(PharaohSphinxWorkContext *context,
    int32_t walker_id, uint8_t next_action)
{
    PharaohWalkerQueryRecord *walker = &context->walkers[walker_id];
    PharaohSphinxWorkEntry *entry = NULL;
    int32_t index;
    int32_t stage = *context->stage;

    walker->is_ghost = 1;
    for (index = 0; index < PHARAOH_SPHINX_WORK_SPOT_COUNT; ++index) {
        PharaohSphinxWorkEntry *candidate = &context->entries[index];
        if (candidate->spot->walker_id == walker_id) {
            if (candidate->stage != stage) goto complete;
            entry = candidate;
            break;
        }
    }

    if (entry == NULL) {
        for (index = 0; index < PHARAOH_SPHINX_WORK_SPOT_COUNT; ++index) {
            PharaohSphinxWorkEntry *candidate = &context->entries[index];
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
        entry->spot->walker_id = (int16_t)walker_id;
        entry->spot->walker_action = walker->action_state;
        pharaoh_monument_spot_start(entry->spot, 0, context->scripts,
            context->script_count, context->random);
    }
    --entry->spot->work_remaining;
    if (entry->spot->work_remaining >= 1) return;
    pharaoh_sphinx_check_stage_done(context);

complete:
    walker->action_state = next_action;
}
