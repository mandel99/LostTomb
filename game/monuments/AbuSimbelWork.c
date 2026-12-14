#include "monuments/AbuSimbelWork.h"

#include "core/StaticObjects.h"

#include <stddef.h>

/* Complete two-callee C translation of Pharaoh.exe 0x00420A90. */
void AbuSimbelCheckStageDone(
    AbuSimbelWorkContext *context, int32_t buildingId,
    int32_t descriptorIndex)
{
    MonumentStageContext *stages = context->stageContext;
    int32_t mainId = MonumentStageMainPart(stages, buildingId);
    int32_t stage = stages->buildings[mainId].abuSimbelStage;
    int32_t index;

    NativeMonumentStageNoop((void *)(uintptr_t)buildingId,
        (void *)(uintptr_t)descriptorIndex);
    for (index = 0; index < AbuSimbelWorkSpotCount; ++index) {
        const AbuSimbelWorkEntry *entry = &context->entries[index];
        if (entry->stage == stage && entry->spot->workRemaining > 0) return;
    }
    AbuSimbelAdvanceStage(stages, context->monumentObject,
        buildingId);
}

/* Complete three-callee C translation of Pharaoh.exe 0x00420B10. */
void AbuSimbelWalkerWorkTickSpot(
    AbuSimbelWorkContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{
    MonumentStageContext *stages = context->stageContext;
    WalkerQueryRecord *walker = &context->walkers[walkerId];
    int32_t mainId = MonumentStageMainPart(stages, buildingId);
    int32_t stage = stages->buildings[mainId].abuSimbelStage;
    AbuSimbelWorkEntry *entry = NULL;
    int32_t index;

    walker->isGhost = 1;
    for (index = 0; index < AbuSimbelWorkSpotCount; ++index) {
        AbuSimbelWorkEntry *candidate = &context->entries[index];
        if (candidate->spot->walkerId == walkerId &&
            candidate->stage == stage &&
            candidate->spot->workRemaining > 0) {
            entry = candidate;
            break;
        }
    }
    if (entry == NULL) {
        for (index = 0; index < AbuSimbelWorkSpotCount; ++index) {
            AbuSimbelWorkEntry *candidate = &context->entries[index];
            if (candidate->spot->walkerId == 0 &&
                candidate->stage == stage &&
                candidate->walkerType == walker->type &&
                candidate->spot->workRemaining > 0) {
                entry = candidate;
                break;
            }
        }
        if (entry == NULL) {
            walker->actionState = doneAction;
            return;
        }
    }

    if (entry->spot->walkerId == 0) {
        MonumentSpotAttachFigure(
            (MonumentSpotAssignment *)(void *)entry->spot,
            context->walkers, walkerId);
        MonumentSpotStart(entry->spot, 0, context->scripts,
            context->scriptCount, context->random);
    }
    --entry->spot->workRemaining;
    if (entry->spot->workRemaining < 1) {
        AbuSimbelCheckStageDone(context, buildingId, index);
        walker->actionState = doneAction;
        entry->spot->mode = 3;
    }
}

/* Complete direct wrapper translation of Pharaoh.exe 0x00401F50. */
void AbuSimbelWalkerWorkTick(
    AbuSimbelWorkContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{
    AbuSimbelWalkerWorkTickSpot(context, buildingId,
        walkerId, doneAction);
}
