#pragma once

#include <stdint.h>

typedef struct BriefingPoint {
    int32_t x;
    int32_t y;
} BriefingPoint;

typedef struct BriefingTradeGoods {
    int32_t firstRow[17];
    int32_t secondRow[17];
} BriefingTradeGoods;

typedef struct BriefingScenario {
    int32_t populationEnabled;
    int32_t population;
    int32_t houses;
    int32_t housesLevel;
    int32_t ratingValues[4];
    uint8_t ratingEnabled[4];
} BriefingScenario;

typedef struct BriefingState {
    uint32_t started; /* native007027A8, shared by entry/draw/scene init */
    uint8_t currentWindowId;
    uint8_t redrawRequested;
    uint8_t scrollUpEnabled;
    uint8_t scrollDownEnabled;
    int32_t originX;
    int32_t originY;
    int32_t windowWidth;
    int32_t windowHeight;
    int32_t difficulty;
    int32_t lineCount;
    int32_t viewportLines;
    int32_t scrollPosition;
    int32_t scrollDrag;
    int32_t scrollMaximum;
    int32_t messageId;
    int32_t panelX;
    int32_t panelY;
    int32_t viewX;
    int32_t viewY;
    int32_t viewWidth;
    int32_t viewHeight;
    int32_t labelProgress;
    int32_t textX;
    int32_t textY;
    int32_t textWidthBlocks;
    int32_t textHeightBlocks;
    int32_t normalFont;
    int32_t linkFont;
    int32_t clipXMin;
    int32_t clipXMax;
    int32_t clipYMin;
    int32_t clipYMax;
} BriefingState;

typedef struct BriefingMessage {
    const char *title;
    const char *subtitle;
    const char *body;
} BriefingMessage;

typedef struct BriefingOperations {
    void *userData;
    void (*loadSelectedMission)(void *userData);
    int32_t (*getMessageId)(void *userData);
    const BriefingMessage *(*messageAt)(void *userData,
        int32_t messageId);
    uint8_t (*campaignHasChoices)(void *userData);
    void (*drawBackground)(void *userData, int32_t imageGroup,
        int32_t imageOffset, int32_t x, int32_t y);
    void (*drawPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);
    void (*drawInnerPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);
    void (*drawLabelFrame)(void *userData, int32_t style, int32_t x,
        int32_t y, int32_t widthBlocks, int32_t immediate,
        int32_t variant);
    int32_t (*drawLanguage)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t fontGroup, int32_t color);
    int32_t (*drawNumber)(void *userData, int32_t value, int32_t prefix,
        int32_t x, int32_t y, int32_t fontGroup, int32_t color);
    void (*drawText)(void *userData, const char *text, int32_t x,
        int32_t y, int32_t fontGroup, int32_t color);
    int32_t (*drawRichText)(void *userData, const char *text, int32_t x,
        int32_t y, int32_t width, int32_t measureOnly,
        int32_t largeLine, int32_t scrollPosition,
        int32_t viewportLines, const BriefingState *layout);
    const char *(*tutorialHint)(void *userData);
    void *loadUserData; /* NULL retains userData for the load callback. */
} BriefingOperations;

typedef struct BriefingInputOperations {
    void *userData;
    void (*setScrollButtonTooltip)(void *userData, int32_t direction,
        int32_t x, int32_t y, int32_t tooltipId);
    int32_t (*handleScrollButton)(void *userData, int32_t direction,
        int32_t x, int32_t y);
    void (*handleScrollbar)(void *userData);
} BriefingInputOperations;

enum BriefingButtonTable {
    BriefingAcceptButton,
    BriefingDifficultyButtons,
    BriefingBackButton
};

typedef struct BriefingWindowInputOperations {
    void *userData;
    int32_t (*handleImageButtons)(void *userData, int32_t x, int32_t y,
        enum BriefingButtonTable table, int32_t count);
    uint8_t (*campaignHasChoices)(void *userData);
    void (*handleScroll)(void *userData);
} BriefingWindowInputOperations;

/* Reused complete 0x35/0x3B input branches of native 0x004D8310.
 * Table owners: 0x00579788, 0x005C81B0 and 0x005797B0 respectively.
 * This helper does not claim completion of the full input dispatcher. */
void BriefingWindowInput(uint8_t windowId, int32_t panelX,
    int32_t panelY, const BriefingWindowInputOperations *operations);

void MissionBriefingSetStarted(BriefingState *state);
int32_t BriefingTradeTooltipResource(
    const BriefingTradeGoods *goods, int32_t originX,
    int32_t originY, int32_t mouseX, int32_t mouseY);

/* Complete typed rendering controller for native 0x0041A180. The operation
   boundary owns the already-separated native text, panel and mission loaders. */
void BriefingDraw(BriefingState *state,
    const BriefingScenario *scenario,
    const BriefingOperations *operations);

/* Complete typed input controller for native 0x00418FE0. */
void BriefingHandleInput(int32_t originX, int32_t originY,
    const BriefingInputOperations *operations);
