#include "scenario/ScenarioStartMission.h"
#include "ui/WindowIds.h"
#include "core/PercentageAdjust.h"

#include <string.h>

_Static_assert(sizeof(void *) != 4 || sizeof(TutorialRule) == 28,
    "native tutorial-rule stride changed");
_Static_assert(offsetof(ScenarioPlayerRuntime, salary) == 0x2c98 &&
    offsetof(ScenarioPlayerRuntime, rankClamped) == 0x2c9c &&
    offsetof(ScenarioPlayerRuntime, kingdomRating) == 0x42d8 &&
    offsetof(ScenarioPlayerRuntime, initialRank) == 0x444c &&
    offsetof(ScenarioPlayerRuntime, personalSavings) == 0x4450 &&
    offsetof(ScenarioPlayerRuntime, tutorialActiveA) == 0x4720 &&
    offsetof(ScenarioPlayerRuntime, tutorialActiveB) == 0x4724 &&
    offsetof(ScenarioPlayerRuntime, difficulty) == 0x47a8,
    "native scenario-start player offsets changed");

void TutorialMissionMenuFlags(int32_t missionId,
    int32_t advisorAccessOverride, const TutorialRule *rules,
    const uint8_t *tutorialFlagsA, uint8_t *tutorialFlagsB)
{
    if (missionId > TutorialLastMission ||
        advisorAccessOverride != 0) {
        for (int32_t flag = 0; flag < TutorialMenuFlagCount;
             ++flag) {
            tutorialFlagsB[flag] = 1;
        }
        return;
    }

    for (int32_t tutorial = 0; tutorial < TutorialRuleCount;
         ++tutorial) {
        const TutorialRule *const rule = &rules[tutorial];
        if (rule->missionThreshold != missionId) continue;

        for (int32_t index = 0; index < rule->itemCount; ++index) {
            tutorialFlagsB[rule->items[index]] =
                tutorialFlagsA[tutorial] != 0;
        }
    }
}

void TutorialMenuCountsStore(
    const TutorialMenuCountsContext *context)
{
    for (int32_t index = 0; index < TutorialMenuButtonCount;
         ++index) {
        *context->buildMenu->selectedCategory =
            context->buildMenu->sidebarButtons[0][index].category;
        context->storedItemCounts[index] =
            BuildMenuCountItems(context->buildMenu);
    }
}

void TutorialMenuCountsCompare(
    const TutorialMenuCountsContext *context)
{
    for (int32_t index = 0; index < TutorialMenuButtonCount;
         ++index) {
        SidebarBuildButton *const button =
            &context->buildMenu->sidebarButtons[0][index];
        *context->buildMenu->selectedCategory = button->category;
        const int32_t currentCount =
            BuildMenuCountItems(context->buildMenu);
        if (context->storedItemCounts[index] < currentCount)
            button->itemsAdded = 1;
    }
}

static uint32_t CopyTerminated(char *destination, const char *source)
{
    uint32_t size = 0;
    do {
        destination[size] = source[size];
        ++size;
    } while (destination[size - 1] != '\0');
    return size;
}

static void EnableTutorialRules(ScenarioStartMissionContext *context,
    int8_t mission)
{
    uint32_t ruleIndex;
    memset(context->tutorialFlagsA, 0, context->tutorialFlagsACount);
    memset(context->tutorialFlagsB, 0, context->tutorialFlagsBCount);

    for (ruleIndex = 0; ruleIndex < context->tutorialRuleCount;
         ++ruleIndex) {
        const TutorialRule *rule = &context->tutorialRules[ruleIndex];
        const uint8_t enabled = mission > rule->missionThreshold;
        int32_t item;
        context->tutorialFlagsA[ruleIndex] = enabled;
        for (item = 0; item < rule->itemCount; ++item)
            context->tutorialFlagsB[rule->items[item]] = enabled;
    }
}

/* Complete typed translation of Pharaoh.exe 0x005405B0. */
void ScenarioStartMission(
    ScenarioStartMissionContext *context, const char *name,
    char forceCampaign)
{
    SettingsFile *settings = context->settings;
    void *const steps = context->stepsUserData != NULL ?
        context->stepsUserData : context->userData;
    char path[100];
    int32_t savedPersonalSavings = settings->personalSavingsLastMission;
    uint8_t savedCurrentMission = (uint8_t)settings->currentMissionId;
    int8_t savedMission = settings->missionId;
    uint8_t savedCampaign = settings->campaign;
    uint8_t savedPreviousLink = settings->previousCampaignLink;
    int8_t savedCampaignLink = settings->campaignLink;
    uint8_t savedReplay = *context->gameIsReplay;
    int32_t loadedCustom;
    int32_t playerIndex;
    ScenarioPlayerRuntime *player;
    int32_t rank;
    uint32_t index;

    CopyTerminated(path, context->pathPrefix);
    CopyTerminated(path + strlen(path), name);
    *context->tutorialLegionsMessagePosted = 1;
    context->resetNativePairs(steps);

    if (settings->isCustomScenario != 0 && forceCampaign == 0) {
        if (!context->mapExists(context->userData, path)) {
            *context->currentWindowId = WindowCity;
            *context->windowRedrawRequested = 1;
            return;
        }
        /* 0x00540A10. The native always has this owner; here the four nested
           contexts under it (0x00540A10, 0x004DE820, 0x004DE600, 0x004D5820)
           are translated but not yet bound, so the call would be NULL. A
           half-bound chain would run the seventeen resets without loading the
           map, which is worse than not entering, so an unbound owner takes
           the same exit as a missing map file. NEXT.md records the wiring. */
        if (context->setupNewGame == NULL) {
            *context->currentWindowId = WindowCity;
            *context->windowRedrawRequested = 1;
            return;
        }
        context->setupNewGame(context->userData,path);
    } else {
        CopyTerminated(context->playerNameDestination,
            settings->playerName);
        if (!context->loadCampaignMission(context->campaignLoadUserData != NULL ?
                context->campaignLoadUserData : context->userData, 0, 0))
            return;
        settings->isCustomScenario = 0;
        player = &context->players[*context->currentPlayer];
        player->treasury = AdjustByPercentage(player->treasury,
            context->difficultyPercentages[settings->difficulty]);
        CopyTerminated(context->playerNameDestination,
            settings->playerName);
    }

    settings->currentMissionId = savedCurrentMission;
    *context->gameIsReplay = savedReplay;
    settings->missionId = savedMission;
    settings->campaign = savedCampaign;
    settings->personalSavingsLastMission = savedPersonalSavings;
    if (savedReplay == 3) {
        savedCampaignLink = (int8_t)CampaignLinkOfMission(
            context->campaignIndex, savedMission);
        if (savedCampaignLink < 0) savedCampaignLink = 0;
        savedPreviousLink = UINT8_C(0xff);
    }
    settings->campaignLink = savedCampaignLink;
    settings->previousCampaignLink = savedPreviousLink;

    playerIndex = *context->currentPlayer;
    player = &context->players[playerIndex];
    loadedCustom = settings->isCustomScenario;
    settings->startingFavor =
        context->startingFavorByDifficulty[settings->difficulty];
    player->kingdomRating = settings->startingFavor;
    player->personalSavings = settings->personalSavingsLastMission;
    if (loadedCustom != 0) player->personalSavings = 0;

    rank = *context->scenarioInitialRank;
    player->initialRank = rank;
    player->rankClamped = rank;
    if (rank > 10) player->rankClamped = 10;
    *context->tutorialFirstMission = 0;
    *context->tutorialFirstFive = 0;
    player->salary = context->salaryByRank[player->rankClamped];
    player->tutorialActiveA = 1;
    for (index = 0; index < 7; ++index)
        *context->tutorialReadyFlags[index] = 1;
    player->tutorialActiveB = 1;

    if (loadedCustom == 0) {
        if (settings->missionId == 0) *context->tutorialFirstMission = 1;
        if (settings->missionId <= 4) *context->tutorialFirstFive = 1;
    }

    if (settings->missionId <= 10 && loadedCustom == 0) {
        EnableTutorialRules(context, settings->missionId);
    } else {
        memset(context->tutorialFlagsA, 1,
            context->tutorialFlagsACount);
        memset(context->tutorialFlagsB, 1,
            context->tutorialFlagsBCount);
    }

    for (index = 0; index < 4; ++index)
        context->finalSteps[index](steps);

    player = &context->players[*context->currentPlayer];
    if (settings->isCustomScenario == 0) {
        player->kingdomRating = settings->startingFavor;
        player->personalSavings = settings->personalSavingsLastMission;
    }
    player->difficulty = settings->difficulty;
    *context->scenarioAnimationFlag =
        (uint8_t)(*context->scenarioAnimationFlag == 1);
    context->initializeWalkerActions(steps);
}
