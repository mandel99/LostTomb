#pragma once

#include <stddef.h>
#include <stdint.h>
#include "scenario/CampaignFile.h"

enum {
    HighScoreCapacity = 100,
    HighScoreFamilyCapacity = 32,
    HighScoreMissionCapacity = 50,
    HighScoreVisibleRows = 20
};

typedef struct HighScoreRecord {
    int32_t score;
    int32_t mission;
    char family[HighScoreFamilyCapacity];
    int32_t detail[6];
    int32_t difficulty;
    int32_t unknown44;
    int32_t valid;
} HighScoreRecord;

typedef struct HighScoresState {
    HighScoreRecord *records; /* 0x00D38708, HighScoreCapacity records */
    const char (*missionNames)[HighScoreMissionCapacity]; /* 0x006FF60C */
    int32_t recordCount; /* 0x00700994 */
    int32_t validCount; /* 0x00D3A4BC */
    int32_t firstVisible; /* 0x00D3A4B8 */
    int32_t originX; /* 0x00E38DA8 */
    int32_t originY; /* 0x00E38DA4 */
    int32_t panelImageBase; /* 0x00F56494 */
    int32_t scrollButtonImageBase;
    int32_t focusedButton;
    int32_t titleFont; /* 0x00F56FB4 */
    int32_t normalFont; /* 0x00F56F8C */
    int32_t smallFont; /* 0x00F56F84 */
    int32_t emptyFont; /* 0x00F56F94 */
    uint8_t *redrawRequest; /* 0x00E38DCA */
    uint8_t *currentWindowId; /* 0x00E38DDA */
    int32_t *textCursorX; /* 0x00E20778 */
    const char *scoreSuffix; /* 0x0057C048, one space */
} HighScoresState;

typedef struct HighScoresOperations {
    void *userData;
    int32_t (*readRecords)(void *userData, const char *path,
        void *destination, size_t byteCount);
    void (*drawPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks); /* 0x00536820 */
    void (*drawInnerPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks); /* 0x00536A30 */
    void (*drawCenteredLanguage)(void *userData, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color); /* 0x004CCB30 */
    int32_t (*drawLanguage)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color); /* 0x004CCBB0 */
    void (*drawText)(void *userData, const char *text, int32_t x,
        int32_t y, int32_t font, int32_t color); /* 0x004CC770 */
    void (*drawNumber)(void *userData, int32_t value, int32_t prefix,
        const char *suffix, int32_t x, int32_t y, int32_t font,
        int32_t color); /* 0x004CCE00 */
    void (*drawSprite)(void *userData, int32_t image, int32_t x, int32_t y); /* 0x0053E590, receiver 0x00F55BB0 */
} HighScoresOperations;

typedef struct HighScoresInput {
    int32_t cursorX;
    int32_t cursorY;
    uint8_t leftPressed;
    uint8_t leftDown;
    uint8_t rightReleased;
} HighScoresInput;

/* Native 0x004C5880 and 0x004C5920. */
int32_t HighScoresRead(HighScoresState *state,
    const HighScoresOperations *operations, const char *path);
int32_t HighScoresLoad(HighScoresState *state,
    const HighScoresOperations *operations, const char *path);
/* Native high-score rows share the campaign mission-name table and count. */
void HighScoresBindCampaign(HighScoresState *state,
    const Campaign *campaign);

/* Native 0x004C5400, 0x004C5450, 0x004C54C0 and 0x004C5660. */
void HighScoresScrollButton(HighScoresState *state,
    int32_t action);
void HighScoresDrawScrollThumb(
    const HighScoresState *state,
    const HighScoresOperations *operations);
void HighScoresDrawRows(const HighScoresState *state,
    const HighScoresOperations *operations);
void HighScoresDrawBackground(HighScoresState *state,
    const HighScoresOperations *operations);
/* The scroll image buttons of the window's foreground table (native
   0x005E01D0), drawn by the foreground pass after the background. */
void HighScoresDrawForeground(const HighScoresState *state,
    const HighScoresOperations *operations);

/* Native 0x004C57D0 and the complete state-0x53 input branch. */
int32_t HighScoresDragScrollbar(HighScoresState *state,
    const HighScoresInput *input);
int32_t HighScoresHandleInput(HighScoresState *state,
    const HighScoresInput *input);
