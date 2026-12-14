#pragma once

#include "runtime/FileReadPart.h"
#include "runtime/SettingsIni.h"
#include "scenario/SavedGameStateRead.h"
#include "scenario/SavedGameInitialize.h"
#include "simulation/FloodSettings.h"
#include "scenario/ScenarioStartMission.h"

#include <stdint.h>

typedef struct CampaignMissionLoadOperations {
    void *userData;
    void (*readSavedGameState)(void *userData, int32_t fileHandle);
    void (*resetFloodplainSettings)(void *userData);
    void (*initializeSavedGame)(void *userData);
} CampaignMissionLoadOperations;

typedef struct CampaignMissionLoadContext {
    const FileReadPartContext *fileReadPart;
    SettingsFile *settings;
    uint32_t *playerCheatsUsed;
    const CampaignMissionLoadOperations *operations;
} CampaignMissionLoadContext;

struct SceneInitializeBindings;
struct SavedSceneStorage;
typedef struct CampaignSceneAttachment {
    struct SavedSceneStorage *scene;
    struct SceneInitializeBindings *bindings;
    SavedGameInitializeOperations *operations;
} CampaignSceneAttachment;

typedef struct CampaignMissionStateContext {
    SavedGameReadContext *read;
    SavedGameInitializeContext *initialize;
    FloodplainSettings *floodplainSettings;
    /* NULL when the caller has already bound its own live storage. */
    const CampaignSceneAttachment *attachment;
} CampaignMissionStateContext;

typedef struct CampaignMissionEntry {
    CampaignMissionLoadContext *load;
    ScenarioStartMissionContext *start;
    BriefingState *briefing;
    const char *scenarioName;
} CampaignMissionEntry;

/* Connect briefing0041A180 -> start005405B0 -> package004D58B0. Scene
 * storage, initialization and all other start/draw operations must be bound
 * before use. The entry and contexts must outlive the briefing window. */
void CampaignMissionBindEntry(CampaignMissionEntry *entry,
    BriefingOperations *briefingOperations);

/* Connect 004D58B0 to its actual C children004D41E0,004BD360,004D52A0.
 * The caller supplies full scene storage and typed initialization operations. */
void CampaignMissionBindState(
    CampaignMissionLoadContext *load,
    CampaignMissionLoadOperations *operations,
    CampaignMissionStateContext *state);

/* Native entry 0x004D58B0. Loads the selected mission state from the root
   mission package and preserves the current difficulty across that load. */
int32_t CampaignMissionLoad(
    const CampaignMissionLoadContext *context, int32_t packageIndex,
    int32_t skipInitialize);
