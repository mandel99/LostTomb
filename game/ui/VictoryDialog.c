#include "ui/VictoryDialog.h"
#include "building/BuildingTypeIds.h"
#include "scenario/PlayerRecord.h"

#include <string.h>
#include "ui/WindowIds.h"

enum {
    VictoryTextGroup = 62,
    VictoryPanelX = 48,
    VictoryPanelY = 128,
    VictoryPanelWidthBlocks = 34,
    VictoryPanelHeightBlocks = 15,
    VictoryPanelWidth = 544,
    VictoryLabel = 6,
    VictoryTextTitle = 0,
    VictoryTextClickToProceed = 2,
    VictoryTextProceed = 3,
    VictoryTextContinue2Years = 4,
    VictoryTextContinue5Years = 5,
    VictoryTextNewGame = 6,
    VictoryTextReplayMission = 37,
    VictoryTextLowerDifficulty = 40,
    MonumentTextGroup = 198
};

enum {
    VictoryResultTextGroup = 148,
    TransitionTextGroup = 147,
    DifficultyTextGroup = 153,
    WindowHintTextGroup = 13,
    WindowHintRightClick = 1,
    ResultTextCulture = 0,
    ResultTextProsperity = 1,
    ResultTextKingdom = 3,
    ResultTextPopulation = 4,
    ResultTextTreasury = 5,
    ResultTextMonuments = 6,
    ResultTextMonths = 7,
    ResultTextDifficulty = 8,
    ResultTextScore = 9,
    ResultTextHighScoreNew = 10,
    ResultTextHighScoreOwnKept = 11,
    ResultTextHighScoreOwnBeaten = 12,
    ResultTextHighScoreOtherKept = 13,
    ResultTextHighScoreOtherBeaten = 14,
    ResultTextMonthsPostfix = 15,
    ResultTextCheated = 16,
    DefeatTextTitle = 1,
    DefeatTextBody = 16,
    DefeatTextTitleLowerDifficulty = 38,
    DefeatTextBodyLowerDifficulty = 39
};

static void SetDialogGeometry(VictoryDialogState *state)
{
    *state->panelX = state->originX + VictoryPanelX;
    *state->panelY = state->originY + VictoryPanelY;
}

static void DrawButton(const VictoryDialogState *state,
    const VictoryDialogOperations *operations, int32_t button,
    int32_t dx, int32_t dy, int32_t widthBlocks, int32_t text)
{
    const int32_t x = *state->panelX + dx;
    const int32_t y = *state->panelY + dy;
    const uint8_t focused = state->focusedButton == button;
    *state->labelFocused = focused;
    operations->drawLargeLabel(operations->userData, VictoryLabel,
        x, y, widthBlocks, focused);
    operations->drawLanguageCentered(operations->userData,
        VictoryTextGroup, text, x, y + 6, widthBlocks * 16,
        state->blackFont, 0);
}

void VictoryDialogDrawBackground(
    VictoryDialogState *state,
    const VictoryDialogOperations *operations)
{
    SetDialogGeometry(state);
    *state->viewX = (1024 - state->screenWidth) / 2;
    *state->viewY = (768 - state->screenHeight) / 2;
    *state->viewWidth = state->screenWidth;
    *state->viewHeight = state->screenHeight;
    operations->drawPanel(operations->userData, *state->panelX,
        *state->panelY, VictoryPanelWidthBlocks,
        VictoryPanelHeightBlocks);
    operations->drawLanguageCentered(operations->userData,
        VictoryTextGroup, VictoryTextTitle, *state->panelX,
        *state->panelY + 16, VictoryPanelWidth, state->largeFont, 0);
    operations->drawLanguageCentered(operations->userData,
        VictoryTextGroup, VictoryTextClickToProceed,
        *state->panelX, *state->panelY + 47, VictoryPanelWidth,
        state->blackFont, 0);
}

void VictoryDialogDrawForeground(
    VictoryDialogState *state,
    const VictoryDialogOperations *operations)
{
    SetDialogGeometry(state);
    if (state->victoryState == VictoryStateWon) {
        DrawButton(state, operations, 1, 32, 112, 30,
            VictoryTextProceed);
        if (state->missionId > 1 || state->scenarioMode != 0 ||
            state->campaignMode != 0) {
            DrawButton(state, operations, 2, 32, 144, 30,
                VictoryTextContinue2Years);
            DrawButton(state, operations, 3, 32, 176, 30,
                VictoryTextContinue5Years);
        }
        return;
    }

    if (operations->defeatOptions(operations->userData) ==
        DefeatNewGame) {
        DrawButton(state, operations, 1, 64, 96, 26,
            VictoryTextNewGame);
    } else if (operations->defeatOptions(operations->userData) ==
        DefeatReplay) {
        DrawButton(state, operations, 1, 64, 96, 9,
            VictoryTextNewGame);
        DrawButton(state, operations, 2, 352, 96, 9,
            VictoryTextReplayMission);
    } else {
        DrawButton(state, operations, 1, 32, 96, 9,
            VictoryTextLowerDifficulty);
        DrawButton(state, operations, 2, 208, 96, 9,
            VictoryTextNewGame);
        DrawButton(state, operations, 3, 384, 96, 9,
            VictoryTextReplayMission);
    }
}

int32_t VictoryCountFinishedMonuments(
    const VictoryMonumentState *state,
    const VictoryMonumentOperations *operations)
{
    MonumentBuildRequirements *const m = state->monuments;
    MonumentResourceDemand *const d = m->demand;
    int32_t count = 0;
    int32_t line = 180;
    for (int32_t slot = 0; slot < 3; ++slot) {
        const int32_t buildingId =
            d->players[*d->currentPlayer].monumentBuildingIds[slot];
        int32_t progress;
        if (buildingId <= 0) continue;
        switch (d->complex->buildings[buildingId].buildingType) {
        case Pyramid: {
            PyramidProgressReport out;
            PyramidBuildProgressReport(d->pyramid, buildingId,
                &out);
            progress = out.percent;
            break;
        }
        case SmallObelisk:
        case LargeObelisk:
            progress =
                d->complex->buildings[buildingId].pyramidWorkPhase;
            break;
        case Sphinx:
            progress = d->players[*d->currentPlayer].sphinxStage *
                100 / 16;
            break;
        case SunTemple:
            progress = SunTempleProgress(d->complex, buildingId,
                NULL);
            break;
        case AlexandriaLibrary:
            progress = LibraryProgress(m->library, buildingId,
                NULL);
            break;
        case Caesareum:
            progress = CaesareumProgress(m->caesareum, buildingId,
                NULL);
            break;
        case Lighthouse:
            progress = LighthouseProgress(m->lighthouse,
                buildingId, NULL);
            break;
        case Mausoleum:
            progress = MausoleumProgress(d->complex, buildingId,
                NULL);
            break;
        case SmallRoyalTomb:
            progress = SmallRoyalTombProgress(m->royalTombs,
                buildingId, NULL);
            break;
        case MediumRoyalTomb:
            progress = MediumRoyalTombProgress(m->royalTombs,
                buildingId, NULL);
            break;
        case GrandRoyalTomb:
            progress = GrandRoyalTombProgress(m->royalTombs,
                buildingId, NULL);
            break;
        case LargeRoyalTomb:
            progress = LargeRoyalTombProgress(m->royalTombs,
                buildingId, NULL);
            break;
        case AbuSimbel:
            progress = AbuSimbelProgress(d->complex->buildings,
                buildingId, NULL);
            break;
        default:
            continue;
        }
        if (progress != 100) continue;

        line += 20;
        ++count;
        operations->drawLanguage(operations->userData,
            MonumentTextGroup,
            d->players[*d->currentPlayer].monumentDefinitionIds[slot],
            state->panelX + 275, state->panelY + line,
            state->blackFont, 0);
    }
    return count;
}

static void DrawRating(VictoryScreenState *state,
    const VictoryScreenOperations *operations, int32_t text,
    int32_t dx, int32_t dy)
{
    *state->textWidth = 0;
    operations->drawLanguage(operations->userData,
        VictoryResultTextGroup, text, *state->panelX + dx,
        *state->panelY + dy, state->blackFont, 0);
    const int32_t value = operations->ratingValue(
        operations->userData, text);
    operations->drawNumber(operations->userData, value,
        *state->panelX + dx + *state->textWidth,
        *state->panelY + dy, state->blackFont, 0);
}

static void DrawExpandedHighScore(VictoryScreenState *state,
    const VictoryScreenOperations *operations, int32_t text,
    const char *name)
{
    char savedName[32];
    char expanded[200];
    const char *const message = operations->languageString(
        operations->userData, VictoryResultTextGroup, text);
    memcpy(savedName, state->playerName, strlen(state->playerName) + 1);
    memcpy(state->playerName, name, strlen(name) + 1);
    operations->expandEventText(operations->userData, message,
        expanded, 200);
    memcpy(state->playerName, savedName, strlen(savedName) + 1);
    operations->drawTextMultiline(operations->userData, expanded,
        *state->panelX + 40, *state->panelY + 340, 544,
        state->blackFont, 0);
}

static void DrawHighScoreResult(VictoryScreenState *state,
    const VictoryScreenOperations *operations)
{
    int32_t text = -1;
    switch (state->highScoreResult) {
    case HighScoreCheated:
        text = ResultTextCheated;
        break;
    case HighScoreNew:
        text = ResultTextHighScoreNew;
        break;
    case HighScoreOwnKept:
        text = ResultTextHighScoreOwnKept;
        break;
    case HighScoreOwnBeaten:
        text = ResultTextHighScoreOwnBeaten;
        break;
    case HighScoreOtherBeaten:
        DrawExpandedHighScore(state, operations,
            ResultTextHighScoreOtherBeaten,
            state->previousHighScoreName);
        return;
    case HighScoreOtherKept:
        DrawExpandedHighScore(state, operations,
            ResultTextHighScoreOtherKept,
            state->missionHighScoreName);
        return;
    default:
        return;
    }
    operations->drawLanguageMultiline(operations->userData,
        VictoryResultTextGroup, text, *state->panelX + 40,
        *state->panelY + 340, 544, state->blackFont, 0);
}

static void DrawDefeat(VictoryScreenState *state,
    const VictoryScreenOperations *operations)
{
    int32_t title = DefeatTextTitle;
    int32_t body = DefeatTextBody;
    if (operations->defeatOptions(operations->userData) >=
        DefeatLowerDifficulty) {
        title = DefeatTextTitleLowerDifficulty;
        body = DefeatTextBodyLowerDifficulty;
    }
    operations->drawPanel(operations->userData, *state->panelX,
        *state->panelY - 7, 34, 16);
    operations->drawLanguageCentered(operations->userData,
        VictoryTextGroup, title, *state->panelX, *state->panelY + 16,
        544, state->largeFont, 0);
    *state->textHeight = 0;
    operations->drawLanguageMultiline(operations->userData,
        VictoryTextGroup, body, *state->panelX + 25,
        *state->panelY + 48, 512, state->blackFont, 0);
}

void VictoryScreenDraw(VictoryScreenState *state,
    const VictoryScreenOperations *operations)
{
    *state->panelX = state->originX + 48;
    *state->panelY = state->originY + 16;
    *state->viewX = (1024 - state->screenWidth) / 2;
    *state->viewY = (768 - state->screenHeight) / 2;
    *state->viewWidth = state->screenWidth;
    *state->viewHeight = state->screenHeight;
    if (state->victoryState != VictoryStateWon) {
        DrawDefeat(state, operations);
        return;
    }

    const uint32_t delta = (uint32_t)state->scenarioStartYear -
        (uint32_t)state->currentYear;
    const uint32_t sign = (uint32_t)((int32_t)delta >> 31);
    const uint32_t years = (delta ^ sign) - sign;
    const int32_t months = (int32_t)((uint32_t)state->currentMonth +
        years * 12u);
    const int32_t score = operations->victoryScore(
        operations->userData, months);
    operations->drawPanel(operations->userData, *state->panelX,
        *state->panelY, 34, 27);
    operations->drawLanguageCentered(operations->userData,
        VictoryTextGroup, VictoryTextTitle, *state->panelX,
        *state->panelY + 16, 544, state->largeFont, 0);
    operations->drawInnerPanel(operations->userData,
        *state->panelX + 16, *state->panelY + 56, 32, 7);
    operations->drawLanguageMultiline(operations->userData,
        TransitionTextGroup,
        operations->transitionTextId(operations->userData),
        *state->panelX + 32, *state->panelY + 64, 496,
        state->whiteFont, 0);

    DrawRating(state, operations, ResultTextCulture, 40, 180);
    DrawRating(state, operations, ResultTextProsperity, 40, 200);
    DrawRating(state, operations, ResultTextKingdom, 40, 220);
    DrawRating(state, operations, ResultTextTreasury, 40, 240);
    DrawRating(state, operations, ResultTextPopulation, 40, 260);
    if (operations->countFinishedMonuments(operations->userData) != 0) {
        operations->drawLanguage(operations->userData,
            VictoryResultTextGroup, ResultTextMonuments,
            *state->panelX + 275, *state->panelY + 180,
            state->blackFont, 0);
    }

    *state->textWidth = 0;
    operations->drawLanguage(operations->userData,
        VictoryResultTextGroup, ResultTextMonths,
        *state->panelX + 120, *state->panelY + 280,
        state->blackFont, 0);
    operations->drawNumber(operations->userData, months,
        *state->panelX + 120 + *state->textWidth,
        *state->panelY + 280, state->blackFont, 0);
    operations->drawLanguage(operations->userData,
        VictoryResultTextGroup, ResultTextMonthsPostfix,
        *state->panelX + 120 + *state->textWidth,
        *state->panelY + 280, state->blackFont, 0);

    *state->textWidth = 0;
    operations->drawLanguage(operations->userData,
        VictoryResultTextGroup, ResultTextDifficulty,
        *state->panelX + 160, *state->panelY + 300,
        state->blackFont, 0);
    operations->drawLanguage(operations->userData,
        DifficultyTextGroup,
        operations->difficulty(operations->userData) + 1,
        *state->panelX + 160 + *state->textWidth,
        *state->panelY + 300, state->blackFont, 0);

    *state->textWidth = 0;
    operations->drawLanguage(operations->userData,
        VictoryResultTextGroup, ResultTextScore,
        *state->panelX + 200, *state->panelY + 320,
        state->blackFont, 0);
    operations->drawNumber(operations->userData, score,
        *state->panelX + 200 + *state->textWidth,
        *state->panelY + 320, state->blackFont, 0);
    DrawHighScoreResult(state, operations);
    operations->drawLanguageCentered(operations->userData,
        WindowHintTextGroup, WindowHintRightClick,
        *state->panelX + 16, *state->panelY + 396, 512,
        state->blackFont, 0);
}

/* Complete typed selection of native button tables at 0x004EA8D0. */
const DefeatButton *DefeatOptions(
    const DefeatOptionState *state)
{
    if (!state->lostByPopulation && state->canReplay &&
        state->housingGoalEnabled && state->housingGoal > 0)
        return state->lowerDifficultyButtons;
    return state->canReplay ? state->replayButtons : state->newGameButtons;
}

/* playerRecords views the players from their salary field (0x00EA4508). */
static ScenarioPlayerRuntime *ReignPlayer(const VictoryContinueState *state)
{
    return (ScenarioPlayerRuntime *)(void *)(state->playerRecords
        - offsetof(ScenarioPlayerRuntime, salary)) + *state->currentPlayer;
}

/* Complete C translation of native 0x004EA770. Another button parameter
   only marks the extension active and closes the dialog. */
void VictoryContinueGoverning(
    const VictoryContinueState *state)
{
    ScenarioPlayerRuntime *const player = ReignPlayer(state);
    int32_t months = 0;
    player->countdownActive = 1;
    if (*state->buttonParameter == 1) months = 24;
    else if (*state->buttonParameter == 2) months = 60;
    if (months != 0) {
        player->countdownValue += months;
        player->countdownExtensionMonths = months;
        player->salary = 0;
        player->rankClamped = 0;
        state->estimateSalary(state->userData);
    }
    *state->forceWin = 0;
    *state->outcome = 0;
    *state->victoryCheated = 0;
    *state->currentWindow = WindowCity;
    *state->redrawRequested = 1;
}

/* Complete C translation of native 0x004EA7F0. */
void VictoryExitToMenu(const VictoryContinueState *state)
{
    ScenarioPlayerRuntime *const player = ReignPlayer(state);
    player->countdownActive = 0;
    player->countdownValue = 0;
    player->countdownExtensionMonths = 0;
    state->showMainMenu(state->userData);
    *state->simulationMode = 0;
    *state->redrawRequested = 1;
}
