#include "monuments/MonumentWorkSpots.h"

#include <stddef.h>

typedef enum WorkSpotKind {
    WorkSpotSunTemple,
    WorkSpotLibrary,
    WorkSpotCaesareum,
    WorkSpotLighthouse
} WorkSpotKind;

static int32_t WorkStage(const MonumentWorkSpotContext *context,
    int32_t buildingId, WorkSpotKind kind)
{
    MonumentStageContext *stages = context->stageContext;
    if (kind == WorkSpotLibrary) {
        buildingId = MonumentStageMainPart(stages, buildingId);
    }
    return stages->buildings[buildingId].monumentStage;
}

static void AdvanceStage(MonumentWorkSpotContext *context,
    int32_t buildingId, WorkSpotKind kind)
{
    MonumentStageContext *stages = context->stageContext;
    if (kind == WorkSpotSunTemple)
        SunTempleAdvanceStage(stages, context->monumentObject,
            buildingId);
    else if (kind == WorkSpotLibrary)
        LibraryAdvanceStage(stages, context->monumentObject,
            buildingId);
    else if (kind == WorkSpotCaesareum)
        CaesareumAdvanceStage(stages, context->monumentObject,
            buildingId);
    else
        LighthouseAdvanceStage(stages, context->monumentObject,
            buildingId);
}

static void CheckStageDone(MonumentWorkSpotContext *context,
    int32_t buildingId, WorkSpotKind kind)
{
    int32_t stage = WorkStage(context, buildingId, kind);
    int32_t index;
    for (index = 0; index < context->entryCount; ++index) {
        MonumentWorkEntry *entry = &context->entries[index];
        if (entry->stage == stage && entry->spot->workRemaining > 0) return;
    }
    AdvanceStage(context, buildingId, kind);
}

static void WalkerWorkTick(MonumentWorkSpotContext *context,
    int32_t buildingId, int32_t walkerId, uint8_t doneAction,
    WorkSpotKind kind)
{
    WalkerQueryRecord *walker = &context->walkers[walkerId];
    MonumentWorkEntry *entry = NULL;
    int32_t stage = WorkStage(context, buildingId, kind);
    int32_t index = kind == WorkSpotCaesareum ? stage : 0;

    walker->isGhost = 1;
    for (; index < context->entryCount; ++index) {
        MonumentWorkEntry *candidate = &context->entries[index];
        if (candidate->spot->walkerId == walkerId) {
            if (candidate->stage != stage) goto complete;
            entry = candidate;
            break;
        }
    }
    if (entry == NULL) {
        for (index = 0; index < context->entryCount; ++index) {
            MonumentWorkEntry *candidate = &context->entries[index];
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
        MonumentSpotAttachFigure(
            (MonumentSpotAssignment *)(void *)entry->spot,
            context->walkers, walkerId);
        MonumentSpotStart(entry->spot, 0, context->scripts,
            context->scriptCount, context->random);
    }
    --entry->spot->workRemaining;
    if (entry->spot->workRemaining >= 1) return;
    CheckStageDone(context, buildingId, kind);
    if (kind == WorkSpotCaesareum)
        context->stageContext->buildings[buildingId].monumentWorkerId = 0; /* native DWORD +0x5C */

complete:
    walker->actionState = doneAction;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004200F0. */
void SunTempleCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId)
{ CheckStageDone(context, buildingId, WorkSpotSunTemple); }

/* Complete three-callee C translation of Pharaoh.exe 0x00420240. */
void SunTempleWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{ WalkerWorkTick(context, buildingId, walkerId, doneAction,
    WorkSpotSunTemple); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420770. */
void LibraryCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId)
{ CheckStageDone(context, buildingId, WorkSpotLibrary); }

/* Complete three-callee C translation of Pharaoh.exe 0x004207E0. */
void LibraryWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{ WalkerWorkTick(context, buildingId, walkerId, doneAction,
    WorkSpotLibrary); }

/* Complete one-callee C translation of Pharaoh.exe 0x00420DC0. */
void CaesareumCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId)
{ CheckStageDone(context, buildingId, WorkSpotCaesareum); }

/* Complete three-callee C translation of Pharaoh.exe 0x00420E20. */
void CaesareumWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{ WalkerWorkTick(context, buildingId, walkerId, doneAction,
    WorkSpotCaesareum); }

/* Complete one-callee C translation of Pharaoh.exe 0x004210C0. */
void LighthouseCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId)
{ CheckStageDone(context, buildingId, WorkSpotLighthouse); }

/* Complete three-callee C translation of Pharaoh.exe 0x00421120. */
void LighthouseWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{ WalkerWorkTick(context, buildingId, walkerId, doneAction,
    WorkSpotLighthouse); }
