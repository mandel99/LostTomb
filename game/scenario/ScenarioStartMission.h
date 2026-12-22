#pragma once

#include "runtime/SettingsIni.h"
#include "scenario/CampaignStart.h"
#include "scenario/TutorialRules.h"
#include "scenario/ScenarioInitCustom.h"
#include "ui/BuildMenu.h"

#include <stdbool.h>
#include <stdint.h>



typedef void (*ScenarioStartStep)(void *userData);

enum { TutorialMenuButtonCount = 12 };
/* The native loops walk sidebar table 0 (0x005C7388): the category at +4
 * selects the menu and the byte at +3 flags new items. */
typedef struct TutorialMenuCountsContext {
    BuildMenuContext *buildMenu;
    int32_t *storedItemCounts; /* 0x006FDC58 */
} TutorialMenuCountsContext;

/* Native entries 0x00417A70 and 0x00417AA0. */
void TutorialMenuCountsStore(
    const TutorialMenuCountsContext *context);
void TutorialMenuCountsCompare(
    const TutorialMenuCountsContext *context);

typedef struct ScenarioStartMissionContext {
    void *userData;
    const char *pathPrefix;
    SettingsFile *settings;
    uint8_t *gameIsReplay;
    uint8_t *tutorialLegionsMessagePosted;
    ScenarioStartStep resetNativePairs;
    bool (*mapExists)(void *userData, char *path);
    void (*setupNewGame)(void *userData,char *path);
    int32_t (*loadCampaignMission)(void *userData, int32_t packageIndex,
        int32_t skipInitialize);
    uint8_t *currentWindowId;
    uint8_t *windowRedrawRequested;
    char *playerNameDestination;
    int32_t *currentPlayer;
    CityRecord *players;
    const int32_t *difficultyPercentages;
    const int32_t *startingFavorByDifficulty;
    const int32_t *salaryByRank;
    const int16_t *scenarioInitialRank;
    const CampaignIndex *campaignIndex;
    uint32_t *tutorialFirstMission;
    uint32_t *tutorialFirstFive;
    uint32_t *tutorialReadyFlags[7];
    const TutorialRule *tutorialRules;
    uint32_t tutorialRuleCount;
    uint8_t *tutorialFlagsA;
    uint32_t tutorialFlagsACount;
    uint8_t *tutorialFlagsB;
    uint32_t tutorialFlagsBCount;
    ScenarioStartStep finalSteps[4];
    uint8_t *openPlay;                 /* 0x00784CBD, normalized to 0/1 */
    ScenarioStartStep initializeWalkerActions;
    void *campaignLoadUserData; /* NULL retains userData. */
    void *stepsUserData; /* NULL retains userData for reset/final/profile. */
} ScenarioStartMissionContext;

void ScenarioStartMission(
    ScenarioStartMissionContext *context, const char *name,
    char forceCampaign);
