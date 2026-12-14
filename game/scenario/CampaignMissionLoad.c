#include "scenario/CampaignMissionLoad.h"

#include "runtime/FileDirectoryReset.h"
#include "scenario/SceneInitializeBindings.h"

static int32_t LoadPackage(void *userData, int32_t package, int32_t skip)
{
    return CampaignMissionLoad(userData, package, skip);
}

static void LoadSelected(void *userData)
{
    CampaignMissionEntry *const entry = userData;
    ScenarioStartMission(entry->start, entry->scenarioName, 0);
    /* These fields are snapshots of the native shared window state. Reload
     * after the child, before briefing tests its early return to city0x01. */
    entry->briefing->currentWindowId = *entry->start->currentWindowId;
    entry->briefing->redrawRequested = *entry->start->windowRedrawRequested;
    entry->briefing->difficulty = entry->start->settings->difficulty;
}

void CampaignMissionBindEntry(CampaignMissionEntry *entry,
    BriefingOperations *operations)
{
    entry->start->settings = entry->load->settings;
    entry->start->loadCampaignMission = LoadPackage;
    entry->start->campaignLoadUserData = entry->load;
    operations->loadSelectedMission = LoadSelected;
    operations->loadUserData = entry;
}

static void ReadSavedState(void *userData, int32_t file)
{
    CampaignMissionStateContext *const state = userData;
    SavedGameStateRead(state->read, file);
}

static void ResetFloodplain(void *userData)
{
    CampaignMissionStateContext *const state = userData;
    FloodplainSettingsInitialize(state->floodplainSettings);
}

static void InitializeSavedState(void *userData)
{
    CampaignMissionStateContext *const state = userData;
    if (state->attachment != NULL) {
        const CampaignSceneAttachment *const a = state->attachment;
        SavedGameBindSceneStorage(a->bindings, a->scene, state->read);
        SavedGameBindScene(a->operations, a->bindings);
    }
    SavedGameInitialize(state->initialize);
}

void CampaignMissionBindState(
    CampaignMissionLoadContext *load,
    CampaignMissionLoadOperations *operations,
    CampaignMissionStateContext *state)
{
    load->operations = operations;
    state->read->settings = load->settings;
    state->read->floodplainSettings = state->floodplainSettings;
    state->initialize->fileVersion = &state->read->chunkIo->fileVersion;
    state->initialize->players = state->read->players;
    state->initialize->currentPlayer = state->read->currentPlayer;
    operations->userData = state;
    operations->readSavedGameState = ReadSavedState;
    operations->resetFloodplainSettings = ResetFloodplain;
    operations->initializeSavedGame = InitializeSavedState;
}

enum {
    CampaignPackageCount = 5,
    CampaignPackagePathBytes = 20,
    CampaignMissionNone = 0x7f,
    CampaignOffsetBytes = (int32_t)sizeof(int32_t),
    CampaignReadOrigin = 0,
    CampaignOpenFlags = FileOpenFlagsNative8000
};

static const char campaignPackagePaths[CampaignPackageCount]
    [CampaignPackagePathBytes] = {
        "mission1.pak",
        "mission2.pak",
        "mission3.pak",
        "mission4.pak",
        "mission5.pak"
    };

int32_t CampaignMissionLoad(
    const CampaignMissionLoadContext *context, int32_t packageIndex,
    int32_t skipInitialize)
{
    int32_t missionOffset;
    int32_t fileHandle;
    int32_t difficulty;
    const char *packagePath;
    const FileReadPartContext *const reader = context->fileReadPart;

    difficulty = context->settings->difficulty;
    if (context->settings->missionId == CampaignMissionNone) {
        return 0;
    }

    packagePath = campaignPackagePaths[packageIndex];
    FileDirectoryReset(reader->directoryReset);
    if (FileReadPart(reader, packagePath, &missionOffset,
            CampaignOffsetBytes,
            (int32_t)context->settings->missionId * CampaignOffsetBytes) ==
        0) {
        return 0;
    }
    if (missionOffset < 1) {
        return 0;
    }

    fileHandle = reader->files->operations->openFile(
        reader->files->userData, packagePath, CampaignOpenFlags);
    if (fileHandle == -1) {
        return 0;
    }
    (void)reader->operations->seekFile(reader->userData, fileHandle,
        missionOffset, CampaignReadOrigin);
    context->operations->readSavedGameState(
        context->operations->userData, fileHandle);
    (void)reader->files->operations->closeFile(reader->files->userData,
        fileHandle);

    context->settings->difficulty = difficulty;
    *context->playerCheatsUsed = 0;
    if (skipInitialize == 0) {
        context->operations->resetFloodplainSettings(
            context->operations->userData);
        context->operations->initializeSavedGame(
            context->operations->userData);
    }
    return 1;
}
