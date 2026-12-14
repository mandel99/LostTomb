#include "core/NativeFunctionIds.h"
#include "scenario/CampaignContinue.h"
#include "ui/MenuModeIds.h"
#include "ui/WindowIds.h"
#include "runtime/PlatformMeasureSpeed.h"

#include <stddef.h>
#include "building/BuildingTypeIds.h"
#include "building/BuildingRecord.h"

enum {
    CampaignContinueCityWindow = 0x01,
    CampaignContinueChoiceWindow = 0x34,
    CampaignContinueBriefingWindow = 0x35,
    CampaignContinueNameWindow = 0x36
};

static void RequestRedraw(CampaignContinueState *state)
{
    *state->redrawRequested = 1;
}

/* Native 0x00418350; reused from MenuCallbacks.c BackToMission. */
void CampaignBriefingBack(CampaignContinueState *state)
{
    if (*state->currentWindowId == CampaignContinueBriefingWindow &&
        (int8_t)state->settings->previousCampaignLink >= 0) {
        *state->currentWindowId = CampaignContinueChoiceWindow;
        state->settings->campaignLink =
            (int8_t)state->settings->previousCampaignLink;
        state->settings->previousCampaignLink = UINT8_C(0xff);
        ActorWalkingNoOperation();
    }
    RequestRedraw(state);
}

void CampaignContinue(CampaignContinueState *state,
    const CampaignContinueOperations *operations)
{
    for (int32_t index = 0; index < 4; ++index) {
        *state->focusIds[index] = 0;
    }
    *state->previousCityOverlay = 0;

    if (*state->currentWindowId == CampaignContinueNameWindow) {
        operations->createPlayer(operations->userData);
        RequestRedraw(state);
        return;
    }

    if (*state->currentWindowId == CampaignContinueChoiceWindow) {
        if ((uint8_t)*state->selectedChoice != 0) {
            operations->storeMissionRecords(operations->userData);
            const int32_t previous = state->settings->campaignLink;
            state->settings->previousCampaignLink = (uint8_t)previous;
            const int32_t next = CampaignFindMission(state->index,
                (uint32_t)(int32_t)(int8_t)state->settings->campaign,
                previous, (int32_t)((*state->selectedChoice & 0xffu) - 1u));
            state->settings->campaignLink = (int8_t)(uint8_t)next;
            const int32_t selected = state->settings->campaignLink;
            if (selected < 0 || selected >= state->index->count) {
                operations->selectionFailure(operations->userData,
                    ActionCampaignContinue);
                return;
            }
            state->settings->missionId = (int8_t)
                state->index->records[selected].link.missionId;
            operations->beginBriefing(operations->userData);
            RequestRedraw(state);
            return;
        }
    } else {
        if (*state->currentWindowId == CampaignContinueBriefingWindow) {
            *state->cityStateWord = 0;
        }
        *state->currentWindowId = CampaignContinueCityWindow;
        *state->transitionMode = 2;
        operations->fadeMusic(operations->userData, 1);
        *state->specialMusicPlaying = 0;
        if (*state->difficulty > state->maximumDifficulty) {
            *state->difficulty = state->maximumDifficulty;
        }
    }
    RequestRedraw(state);
}

static char *AppendString(char *destination, const char *source)
{
    while (*destination != '\0') ++destination;
    while ((*destination++ = *source++) != '\0') { }
    return destination - 1;
}

uint8_t MissionReplayAvailable(
    const MissionReplayAvailabilityState *state,
    const MissionReplayAvailabilityOperations *operations)
{
    char path[100];

    if (state->scenarioMode != 0) {
        path[0] = '\0';
        AppendString(path, state->mapsPrefix);
        AppendString(path, state->scenarioFilename);
        return operations->customMapReplayAvailable(
            operations->userData, path) != 0;
    }
    if (state->gameIsReplay == 1) {
        path[0] = '\0';
        AppendString(path,
            operations->playerDirectory(operations->userData));
        AppendString(path, state->pathSeparator);
        AppendString(path, state->replaySaveName);
        void *const file = operations->openFile(operations->userData, path,
            state->readMode);
        if (file == NULL) return 0;
        (void)operations->closeFile(operations->userData, file);
    }
    return 1;
}

void MissionReplay(MissionReplayState *state,
    const MissionReplayOperations *operations)
{
    char path[100] = { 0 };
    *state->pendingLoad = 0;

    if (state->scenarioMode == 0) {
        if (*state->gameIsReplay != 1) {
            *state->briefingFlag = 0;
            operations->beginBriefing(operations->userData);
            return;
        }

        AppendString(path, operations->playerDirectory(
            operations->userData));
        AppendString(path, "\\");
        AppendString(path, "autosave_replay.sav");
        void *const file = operations->openFile(
            operations->userData, path, "rb");
        if (file == 0) {
            operations->showMainMenu(operations->userData);
            return;
        }
        operations->closeFile(operations->userData, file);
        *state->selectionFlag = 0;
        *state->selectionByte = 0;
        operations->loadSavedGame(operations->userData, path);
    } else {
        *state->gameIsReplay = 0;
        operations->loadCustomMap(operations->userData,
            state->scenarioFilename, 0);
    }

    *state->currentWindowId = WindowCity;
    *state->redrawRequested = 1;
}

void MissionAdvance(MissionAdvanceState *state,
    const MissionAdvanceOperations *operations)
{
    int32_t next = -1;
    uint8_t choicePending = 0;

    *state->lastCityValueA = state->currentCityValueA;
    *state->lastCityValueB = state->currentCityValueB;
    ++*state->missionRunCount;

    if (state->scenarioMode == 0) {
        const int32_t selected = state->settings->campaignLink;
        if (selected >= 0 && selected < state->index->count) {
            state->index->records[selected].link.played = 1;
            (void)operations->saveProfile(state->campaign,
                operations->recordPath(operations->userData));
        }

        next = CampaignFindMission(state->index,
            (uint32_t)(int32_t)(int8_t)state->settings->campaign,
            state->settings->campaignLink, 0);
        if ((*state->gameIsReplay == 2 || *state->gameIsReplay == 1) &&
            next >= 0) {
            operations->storeMissionRecords(operations->userData);
            const int32_t current = state->settings->campaignLink;
            if (current >= 0 && current < state->index->count) {
                if (state->index->records[current].link.choiceCount < 2) {
                    state->settings->previousCampaignLink =
                        (uint8_t)state->settings->campaignLink;
                    state->settings->campaignLink = (int8_t)next;
                    state->settings->missionId = (int8_t)
                        state->index->records[next].link.missionId;
                } else {
                    choicePending = 1;
                }
            }
        } else if (state->settings->missionId == 0x28) {
            /* Record the large royal tomb position; the native loop has no
               active check. */
            for (int32_t index = 1; index < state->buildingCount; ++index) {
                const BuildingRecord *const building =
                    &state->buildings[index];
                if (building->buildingType == LargeRoyalTomb) {
                    state->specialPositions->largeRoyalTombX =
                        (uint16_t)(building->x + 1u);
                    state->specialPositions->largeRoyalTombY =
                        (uint16_t)(building->y + 17u);
                }
            }
            (void)operations->saveProfile(state->campaign,
                operations->recordPath(operations->userData));
        }
    }

    for (int32_t value = 0; value < 3; ++value) {
        state->cityEndValues[value] = 0;
    }

    if (state->scenarioMode != 0) {
        *state->selectionFlag = 0;
        *state->selectionByte = 0;
        *state->mapCampaignMode = MapSelectionListCustomMaps;
        *state->mapMode = MapSelectionInfoObjectives;
        operations->showMapSelection(operations->userData);
        goto done;
    }
    if (next >= 0 && *state->gameIsReplay != 3) {
        if (choicePending != 0) {
            *state->selectedChoice = 0;
            *state->currentWindowId = WindowMissionChoice;
        } else {
            operations->beginBriefing(operations->userData);
        }
        goto done;
    }

    if (*state->gameIsReplay == 1) {
        const int32_t chapter = (int32_t)(int8_t)state->settings->campaign + 1;
        *state->latestPeriod = (uint32_t)chapter;
        if (chapter == 5) {
            const char *const movie = state->settings->cpu < 233 ?
                state->winMovieSmall : state->winMovieBig;
            operations->playVideo(state->videoPlayer, movie,
                (state->screenWidth - 480) / 2,
                (state->screenHeight - 286) / 2);
        } else if (chapter < 9) {
            *state->selectedPeriod = (uint32_t)chapter;
            *state->campaignMenuMode = CampaignMenuFamily;
            *state->currentWindowId = WindowCampaignMenu;
            goto done;
        }
    }
    operations->showMainMenu(operations->userData);

done:
    *state->simulationFlagA = 0;
    *state->simulationFlagB = 0;
    *state->redrawRequested = 1;
}

void DefeatReplayMission(MissionReplayState *state,
    const MissionReplayOperations *operations)
{
    MissionReplay(state, operations);
}
