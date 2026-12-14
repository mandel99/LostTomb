#pragma once

#include <stdint.h>

#include "monuments/BuildRequirements.h"

enum VictoryState {
    VictoryStateLost = 0,
    VictoryStateWon = 1
};

enum DefeatOptionsContext {
    DefeatNewGame = 1,
    DefeatReplay = 2,
    DefeatLowerDifficulty = 3
};

typedef struct VictoryDialogState {
    int32_t originX;
    int32_t originY;
    int32_t screenWidth;
    int32_t screenHeight;
    uint8_t victoryState;
    int32_t focusedButton;
    int8_t missionId;
    int32_t scenarioMode;
    uint8_t campaignMode;
    int32_t largeFont;
    int32_t blackFont;
    int32_t *panelX;
    int32_t *panelY;
    int32_t *viewX;
    int32_t *viewY;
    int32_t *viewWidth;
    int32_t *viewHeight;
    uint8_t *labelFocused;     /* 0x00E2079A, set before each label */
} VictoryDialogState;

typedef struct VictoryDialogOperations {
    void *userData;
    void (*drawPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);       /* 0x00536820 */
    void (*drawLargeLabel)(void *userData, int32_t label,
        int32_t x, int32_t y, int32_t widthBlocks, int32_t focused); /* 0x00536710 */
    void (*drawLanguageCentered)(void *userData, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color);                      /* 0x004CCB30 */
    int32_t (*defeatOptions)(void *userData);            /* 0x004EA880 */
} VictoryDialogOperations;

/* Complete typed translations of native 0x004191F0 and 0x00419DB0. */
void VictoryDialogDrawBackground(
    VictoryDialogState *state,
    const VictoryDialogOperations *operations);
void VictoryDialogDrawForeground(
    VictoryDialogState *state,
    const VictoryDialogOperations *operations);

/* The current player's three monument slots, their building records and
   progress getters come from the monument requirements; the monument name
   is the slot's definition id. */
typedef struct VictoryMonumentState {
    MonumentBuildRequirements *monuments;
    int32_t panelX;    /* 0x00F53DB8 */
    int32_t panelY;    /* 0x00F53DB4 */
    int32_t blackFont; /* 0x00F56F8C */
} VictoryMonumentState;

typedef struct VictoryMonumentOperations {
    void *userData;
    void (*drawLanguage)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color); /* 0x004CCBB0 */
} VictoryMonumentOperations;

/* Complete typed translation of native 0x004192B0. */
int32_t VictoryCountFinishedMonuments(
    const VictoryMonumentState *state,
    const VictoryMonumentOperations *operations);

enum HighScoreResult {
    HighScoreNone = 0,
    HighScoreCheated = 1,
    HighScoreNew = 2,
    HighScoreOwnKept = 3,
    HighScoreOwnBeaten = 4,
    HighScoreOtherBeaten = 5,
    HighScoreOtherKept = 6
};

typedef struct VictoryScreenState {
    int32_t originX;
    int32_t originY;
    int32_t screenWidth;
    int32_t screenHeight;
    uint8_t victoryState;
    int32_t scenarioStartYear;
    int32_t currentYear;
    int32_t currentMonth;
    int32_t highScoreResult;
    char *playerName;
    const char *previousHighScoreName;
    const char *missionHighScoreName;
    int32_t largeFont;
    int32_t whiteFont;
    int32_t blackFont;
    int32_t *textWidth; /* 0x00E20778 */
    int32_t *textHeight; /* 0x00E20774, the defeat text resets it */
    int32_t *panelX;
    int32_t *panelY;
    int32_t *viewX;
    int32_t *viewY;
    int32_t *viewWidth;
    int32_t *viewHeight;
} VictoryScreenState;

typedef struct VictoryScreenOperations {
    void *userData;
    int32_t (*defeatOptions)(void *userData);
    int32_t (*victoryScore)(void *userData, int32_t months);
    int32_t (*transitionTextId)(void *userData);
    int32_t (*ratingValue)(void *userData, int32_t ratingText);
    int32_t (*difficulty)(void *userData);
    int32_t (*countFinishedMonuments)(void *userData);
    const char *(*languageString)(void *userData, int32_t group,
        int32_t entry);
    void (*expandEventText)(void *userData, const char *source,
        char *destination, int32_t capacity);
    void (*drawPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);
    void (*drawInnerPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);
    void (*drawLanguage)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color);
    void (*drawLanguageCentered)(void *userData, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color);
    void (*drawLanguageMultiline)(void *userData, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color);
    void (*drawNumber)(void *userData, int32_t value,
        int32_t x, int32_t y, int32_t font, int32_t color);
    void (*drawTextMultiline)(void *userData, const char *text,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color);
} VictoryScreenOperations;

/* Complete typed translation of native 0x004194C0. Drawing operations update
   *textWidth exactly as the native bitmap-text routines update gTextWidth. */
void VictoryScreenDraw(VictoryScreenState *state,
    const VictoryScreenOperations *operations);


/* One 0x1C-byte generic button record of a defeat dialog button table. */
typedef struct DefeatButton {
    uint8_t bytes[0x1c];
} DefeatButton;

/* housingGoal is the current player's cell 0x00EA6018 in its 0x49D8-byte
   player record. The tables are the dialog's native button records. */
typedef struct DefeatOptionState {
    uint8_t lostByPopulation; /* 0x00EA17FC */
    uint8_t canReplay; /* 0x00EA1380 */
    int32_t housingGoalEnabled; /* 0x00784C48 */
    int32_t housingGoal;
    const DefeatButton *newGameButtons; /* 0x005C6628 */
    const DefeatButton *replayButtons; /* 0x005C6648 */
    const DefeatButton *lowerDifficultyButtons; /* 0x005C6680 */
} DefeatOptionState;

/* Native 0x004EA8D0: the button table of the defeat dialog
   (DefeatOptionsContext names the three choices). */
const DefeatButton *DefeatOptions(
    const DefeatOptionState *state);

/* The victory dialog's "continue governing" and the dialogs' exit button.
   The player's record holds the reign extension at +0x1838 (active),
   +0x183C (months granted in all) and +0x1840 (months of this term). */
typedef struct VictoryContinueState {
    const int32_t *currentPlayer;   /* 0x00EAAC28 */
    uint8_t *playerRecords;         /* 0x00EA4508, 0x49D8 bytes each */
    const int32_t *buttonParameter; /* 0x00D3B198: 1 two years, 2 five */
    uint8_t *forceWin;              /* 0x00E38DD8 */
    uint8_t *outcome;                /* 0x00E38DD9 */
    uint8_t *victoryCheated;        /* 0x00E38DD7 */
    uint8_t *currentWindow;         /* 0x00E38DDA */
    uint8_t *redrawRequested;       /* 0x00E38DCA */
    uint32_t *simulationMode;       /* 0x00BC9694 */
    void *userData;
    void (*estimateSalary)(void *userData); /* 0x0045A970 */
    void (*showMainMenu)(void *userData);  /* 0x004CB6A0 */
} VictoryContinueState;

void VictoryContinueGoverning(
    const VictoryContinueState *state); /* 0x004EA770 */
void VictoryExitToMenu(
    const VictoryContinueState *state); /* 0x004EA7F0 */
