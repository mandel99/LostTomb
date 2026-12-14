#include "monuments/SphinxWork.h"

#include <stddef.h>

/* Complete one-callee C translation of Pharaoh.exe 0x0053D820. */
void SphinxAdvanceStage(SphinxWorkContext *context)
{
    int16_t stage = *context->stage;

    if (stage != 0 && stage < 16) {
        stage = (int16_t)(stage + 1);
        *context->stage = stage;
        SphinxLoadStageLibraries(context->spriteLibraries, stage,
            context->stageLibraryNames, context->fixedLibraryName);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004200B0. */
void SphinxCheckStageDone(SphinxWorkContext *context)
{
    int32_t index;
    int32_t stage = *context->stage;

    for (index = 0; index < SphinxWorkSpotCount; ++index) {
        const SphinxWorkEntry *entry = &context->entries[index];
        if (entry->stage == stage && entry->spot->workRemaining > 0) return;
    }
    SphinxAdvanceStage(context);
}

/* Complete three-callee C translation of Pharaoh.exe 0x00420130.  The native
   first scalar argument is unused and is intentionally absent here. */
void SphinxWalkerWorkTick(SphinxWorkContext *context,
    int32_t walkerId, uint8_t nextAction)
{
    WalkerQueryRecord *walker = &context->walkers[walkerId];
    SphinxWorkEntry *entry = NULL;
    int32_t index;
    int32_t stage = *context->stage;

    walker->isGhost = 1;
    for (index = 0; index < SphinxWorkSpotCount; ++index) {
        SphinxWorkEntry *candidate = &context->entries[index];
        if (candidate->spot->walkerId == walkerId) {
            if (candidate->stage != stage) goto complete;
            entry = candidate;
            break;
        }
    }

    if (entry == NULL) {
        for (index = 0; index < SphinxWorkSpotCount; ++index) {
            SphinxWorkEntry *candidate = &context->entries[index];
            if (candidate->spot->walkerId == 0 &&
                candidate->stage == stage &&
                candidate->walkerType == walker->type &&
                candidate->spot->workRemaining > 0) {
                entry = candidate;
                break;
            }
        }
        if (entry == NULL) goto complete;
    }

    if (entry->spot->walkerId == 0) {
        entry->spot->walkerId = (int16_t)walkerId;
        entry->spot->walkerAction = walker->actionState;
        MonumentSpotStart(entry->spot, 0, context->scripts,
            context->scriptCount, context->random);
    }
    --entry->spot->workRemaining;
    if (entry->spot->workRemaining >= 1) return;
    SphinxCheckStageDone(context);

complete:
    walker->actionState = nextAction;
}
