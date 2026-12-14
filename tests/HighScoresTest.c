#include "ui/HighScores.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
    return 1; \
} } while (0)

typedef struct TestContext {
    HighScoreRecord source[HighScoreCapacity];
    int32_t readResult;
    size_t readSize;
    int32_t panelCalls;
    int32_t innerPanelCalls;
    int32_t centeredCalls;
    int32_t languageCalls;
    int32_t textCalls;
    int32_t numberCalls;
    int32_t spriteCalls;
    int32_t lastGroup;
    int32_t lastEntry;
    int32_t lastImage;
    int32_t lastX;
    int32_t lastY;
} TestContext;

static int32_t ReadRecords(void *userData, const char *path,
    void *destination, size_t byteCount)
{
    TestContext *const test = userData;
    CHECK(strcmp(path, "save\\highscore.jas") == 0);
    test->readSize = byteCount;
    memcpy(destination, test->source, byteCount);
    return test->readResult;
}

static void DrawPanel(void *userData, int32_t x, int32_t y,
    int32_t width, int32_t height)
{
    TestContext *const test = userData;
    ++test->panelCalls;
    test->lastX = x;
    test->lastY = y;
    (void)width;
    (void)height;
}

static void DrawInnerPanel(void *userData, int32_t x, int32_t y,
    int32_t width, int32_t height)
{
    TestContext *const test = userData;
    ++test->innerPanelCalls;
    test->lastX = x;
    test->lastY = y;
    (void)width;
    (void)height;
}

static void DrawCenteredLanguage(void *userData, int32_t group,
    int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t font, int32_t color)
{
    TestContext *const test = userData;
    ++test->centeredCalls;
    test->lastGroup = group;
    test->lastEntry = entry;
    test->lastX = x;
    test->lastY = y;
    (void)width;
    (void)font;
    (void)color;
}

static int32_t DrawLanguage(void *userData, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t font, int32_t color)
{
    TestContext *const test = userData;
    ++test->languageCalls;
    test->lastGroup = group;
    test->lastEntry = entry;
    test->lastX = x;
    test->lastY = y;
    (void)font;
    (void)color;
    return x + 17;
}

static void DrawText(void *userData, const char *text, int32_t x,
    int32_t y, int32_t font, int32_t color)
{
    TestContext *const test = userData;
    ++test->textCalls;
    test->lastX = x;
    test->lastY = y;
    (void)text;
    (void)font;
    (void)color;
}

static void DrawNumber(void *userData, int32_t value, int32_t width,
    int32_t x, int32_t y, int32_t font, int32_t color)
{
    TestContext *const test = userData;
    ++test->numberCalls;
    test->lastX = x;
    test->lastY = y;
    (void)value;
    (void)width;
    (void)font;
    (void)color;
}

static void DrawSprite(void *userData, int32_t image, int32_t x, int32_t y)
{
    TestContext *const test = userData;
    ++test->spriteCalls;
    test->lastImage = image;
    test->lastX = x;
    test->lastY = y;
}

static HighScoresOperations Operations(TestContext *test)
{
    HighScoresOperations result = {0};
    result.userData = test;
    result.readRecords = ReadRecords;
    result.drawPanel = DrawPanel;
    result.drawInnerPanel = DrawInnerPanel;
    result.drawCenteredLanguage = DrawCenteredLanguage;
    result.drawLanguage = DrawLanguage;
    result.drawText = DrawText;
    result.drawNumber = DrawNumber;
    result.drawSprite = DrawSprite;
    return result;
}

static int TestLoad(void)
{
    TestContext test = {0};
    HighScoresState state = {0};
    const HighScoresOperations ops = Operations(&test);

    state.recordCount = 4;
    test.readResult = 1;
    test.source[0].valid = 1;
    test.source[2].valid = 3;
    CHECK(HighScoresLoad(&state, &ops,
        "save\\highscore.jas") == 1);
    CHECK(test.readSize == 0x1db0u);
    CHECK(state.validCount == 2);
    test.readResult = 0;
    CHECK(HighScoresLoad(&state, &ops,
        "save\\highscore.jas") == 0);
    CHECK(state.validCount == 0);
    return 0;
}

static int TestInput(void)
{
    HighScoresState state = {0};
    HighScoresInput input = {0};
    uint8_t redraw = 0;
    uint8_t window = 0x53;

    state.validCount = 25;
    state.redrawRequest = &redraw;
    state.currentWindowId = &window;
    HighScoresScrollButton(&state, 0);
    CHECK(state.firstVisible == 0 && redraw == 0);
    HighScoresScrollButton(&state, 1);
    CHECK(state.firstVisible == 1 && redraw == 2);
    state.firstVisible = 5;
    redraw = 0;
    HighScoresScrollButton(&state, 1);
    CHECK(state.firstVisible == 5 && redraw == 0);
    HighScoresScrollButton(&state, 2);
    CHECK(state.firstVisible == 5 && redraw == 0);

    input.cursorX = 600;
    input.cursorY = 401;
    input.leftDown = 1;
    CHECK(HighScoresDragScrollbar(&state, &input) == 1);
    CHECK(state.firstVisible == 5 && redraw == 2);
    input.cursorX = 601;
    CHECK(HighScoresDragScrollbar(&state, &input) == 0);

    input.leftDown = 0;
    input.rightReleased = 1;
    CHECK(HighScoresHandleInput(&state, &input) == 1);
    CHECK(window == 0 && redraw == 1);
    return 0;
}

static int TestDraw(void)
{
    TestContext test = {0};
    HighScoresState state = {0};
    const HighScoresOperations ops = Operations(&test);
    uint8_t redraw = 0;
    char missions[HighScoreCapacity]
        [HighScoreMissionCapacity] = {{0}};

    state.recordCount = 1;
    state.validCount = 1;
    state.records[0].valid = 1;
    state.records[0].difficulty = 2;
    state.records[0].score = 1234;
    memcpy(state.records[0].family, "Family", 7);
    memcpy(missions[0], "Mission", 8);
    state.missionNames = missions;
    state.panelImageBase = 1000;
    state.redrawRequest = &redraw;
    HighScoresDrawBackground(&state, &ops);
    CHECK(test.panelCalls == 1);
    CHECK(test.innerPanelCalls == 2);
    CHECK(test.centeredCalls == 2);
    CHECK(test.languageCalls == 6);
    CHECK(test.textCalls == 2);
    CHECK(test.numberCalls == 1);
    CHECK(test.spriteCalls == 0);
    CHECK(redraw == 1);

    memset(&test, 0, sizeof(test));
    state.validCount = 25;
    state.firstVisible = 5;
    HighScoresDrawScrollThumb(&state, &ops);
    CHECK(test.spriteCalls == 1);
    CHECK(test.lastImage == 1039);
    CHECK(test.lastX == 584);
    CHECK(test.lastY == 387);
    return 0;
}

int main(void)
{
    CHECK(TestLoad() == 0);
    CHECK(TestInput() == 0);
    CHECK(TestDraw() == 0);
    return 0;
}
