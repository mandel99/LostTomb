#include "ui/Briefing.h"
#include "runtime/MouseUpdate.h"

/* Complete one-callee C translation of Pharaoh.exe 0x004C92A0. */
int32_t BriefingTradeTooltipResource(
    const BriefingTradeGoods *goods, int32_t originX,
    int32_t originY, int32_t mouseX, int32_t mouseY)
{
    int32_t column;
    for (column = 0; column < 17; ++column) {
        const int32_t first = goods->firstRow[column];
        const int32_t second = goods->secondRow[column];
        const int32_t x = first * 35 + 21 + originX;
        if (MouseInsideRect(mouseX, mouseY,
            x, originY + 50, 24, 24)) {
            return first;
        }
        if (second != 27 && second >= 0 && second < 36 &&
            MouseInsideRect(mouseX, mouseY,
                x, originY + 134, 24, 24)) {
            return second;
        }
    }
    return 0;
}

enum {
    BriefingWindowCity = 0x01,
    BriefingWindowMain = 0x35,
    BriefingPanelInset = 16,
    BriefingPanelColumns = 38,
    BriefingPanelRows = 28,
    BriefingTextColumns = 35,
    BriefingTextGroup = 62,
    BriefingExitText = 7,
    BriefingGoalTitleText = 10,
    BriefingPopulationText = 11,
    BriefingGoalFirstText = 12,
    BriefingGoalCount = 4,
    BriefingBackgroundGroup = 18,
    BriefingTitleFont = 640,
    BriefingBodyFont = 635,
    BriefingHeadingFont = 637,
    BriefingGoalFont = 638,
    BriefingDifficultyPrefixGroup = 44,
    BriefingDifficultyPrefixText = 216,
    BriefingDifficultyGroup = 153,
    BriefingHousingGroup = 29,
    BriefingHousingFirstText = 20,
    BriefingBackGroup = 13,
    BriefingBackText = 4,
    BriefingFrameStyle = 6,
    BriefingFrameColumns = 15,
    BriefingTextWidth = 35 * 16 - 16,
    BriefingViewportLines = 14
};

static const BriefingPoint goalPositions[6] = {
    {32, 90}, {288, 90}, {32, 112},
    {288, 112}, {32, 134}, {288, 134}
};

/* Complete C translation of Pharaoh.exe 0x00417E70. */
void MissionBriefingSetStarted(BriefingState *state)
{
    state->started = 1;
}

static void DrawGoalFrame(const BriefingOperations *operations,
    int32_t panelX, int32_t panelY, BriefingPoint point,
    int32_t widthBlocks)
{
    operations->drawLabelFrame(operations->userData,
        BriefingFrameStyle, panelX + point.x, panelY + point.y,
        widthBlocks, 0, 1);
}

static int32_t DrawGoalNumber(const BriefingOperations *operations,
    int32_t value, int32_t x, int32_t y)
{
    return operations->drawNumber(operations->userData, value, '@',
        x, y, BriefingGoalFont, 0);
}

void BriefingDraw(BriefingState *state,
    const BriefingScenario *scenario,
    const BriefingOperations *operations)
{
    int32_t position;

    if (state->started == 0) {
        state->started = 1;
        operations->loadSelectedMission(operations->loadUserData != 0 ?
            operations->loadUserData : operations->userData);
        if (state->currentWindowId == BriefingWindowCity) return;
    }
    state->messageId = operations->getMessageId(operations->userData);
    const BriefingMessage *const message = operations->messageAt(
        operations->userData, state->messageId);
    const int32_t panelX = state->originX + BriefingPanelInset;
    const int32_t panelY = state->originY + BriefingPanelInset;
    state->panelX = panelX;
    state->panelY = panelY;
    state->viewWidth = state->windowWidth;
    state->viewHeight = state->windowHeight;
    state->viewX = (1024 - state->windowWidth) / 2;
    state->viewY = (768 - state->windowHeight) / 2;
    state->textWidthBlocks = BriefingTextColumns;
    if (state->redrawRequested == 1) {
        operations->drawBackground(operations->userData,
            BriefingBackgroundGroup, 1, 0, 0);
    }

    operations->drawPanel(operations->userData, panelX, panelY,
        BriefingPanelColumns, BriefingPanelRows);
    operations->drawText(operations->userData, message->title,
        panelX + 16, panelY + 16, BriefingTitleFont, 0);
    operations->drawText(operations->userData, message->subtitle,
        panelX + 16, panelY + 46, BriefingBodyFont, 0);
    (void)operations->drawLanguage(operations->userData,
        BriefingTextGroup, BriefingExitText,
        panelX + 476, panelY + 417, BriefingBodyFont, 0);
    if (state->currentWindowId == BriefingWindowMain &&
        operations->campaignHasChoices(operations->userData) != 0) {
        (void)operations->drawLanguage(operations->userData,
            BriefingBackGroup, BriefingBackText,
            panelX + 50, panelY + 419, BriefingBodyFont, 0);
    }

    int32_t difficultyX = operations->drawLanguage(operations->userData,
        BriefingDifficultyPrefixGroup,
        BriefingDifficultyPrefixText, panelX + 150, panelY + 417,
        BriefingBodyFont, 0);
    (void)operations->drawLanguage(operations->userData,
        BriefingDifficultyGroup, state->difficulty + 1,
        difficultyX, panelY + 417, BriefingBodyFont, 0);

    operations->drawInnerPanel(operations->userData,
        panelX + 16, panelY + 64, BriefingTextColumns + 1, 6);
    (void)operations->drawLanguage(operations->userData,
        BriefingTextGroup, BriefingGoalTitleText,
        panelX + 32, panelY + 72, BriefingHeadingFont, 0);

    state->labelProgress = 100;
    position = scenario->populationEnabled != 0;
    if (scenario->populationEnabled != 0) {
        const BriefingPoint point = goalPositions[0];
        DrawGoalFrame(operations, panelX, panelY, point,
            BriefingFrameColumns);
        int32_t x = operations->drawLanguage(operations->userData,
            BriefingTextGroup, BriefingPopulationText,
            panelX + point.x + 8, panelY + point.y + 3,
            BriefingGoalFont, 0);
        (void)DrawGoalNumber(operations, scenario->population, x,
            panelY + point.y + 3);
    }
    if (scenario->houses != 0 && position < 6) {
        const BriefingPoint point = goalPositions[position++];
        DrawGoalFrame(operations, panelX, panelY, point,
            BriefingFrameColumns);
        int32_t x = DrawGoalNumber(operations, scenario->houses,
            panelX + point.x + 8, panelY + point.y + 3);
        (void)operations->drawLanguage(operations->userData,
            BriefingHousingGroup,
            scenario->housesLevel + BriefingHousingFirstText,
            x, panelY + point.y + 3, BriefingGoalFont, 0);
    }
    for (int32_t goal = 0; goal < BriefingGoalCount && position < 6;
         ++goal) {
        if (scenario->ratingEnabled[goal] != 0) {
            const BriefingPoint point = goalPositions[position++];
            DrawGoalFrame(operations, panelX, panelY, point,
                BriefingFrameColumns);
            int32_t x = operations->drawLanguage(operations->userData,
                BriefingTextGroup, BriefingGoalFirstText + goal,
                panelX + point.x + 8, panelY + point.y + 3,
                BriefingGoalFont, 0);
            (void)DrawGoalNumber(operations,
                scenario->ratingValues[goal], x,
                panelY + point.y + 3);
        }
    }

    const char *const hint = operations->tutorialHint != 0 ?
        operations->tutorialHint(operations->userData) : 0;
    if (hint != 0) {
        const BriefingPoint point = goalPositions[4];
        DrawGoalFrame(operations, panelX, panelY, point,
            BriefingTextColumns - 1);
        operations->drawText(operations->userData, hint,
            panelX + point.x + 8, panelY + point.y + 3,
            BriefingGoalFont, 0);
    }

    operations->drawInnerPanel(operations->userData,
        panelX + 16, panelY + 168, BriefingTextColumns - 2, 15);
    state->normalFont = BriefingHeadingFont;
    state->linkFont = BriefingGoalFont;
    state->textX = panelX - 6;
    state->textY = panelY + 170;
    if (state->lineCount == 0) {
        state->textHeightBlocks = 15;
        state->viewportLines = BriefingViewportLines;
        state->scrollUpEnabled = 1;
        state->scrollDownEnabled = 1;
        state->lineCount = operations->drawRichText(
            operations->userData, message->body, panelX + 32,
            panelY + 184, BriefingTextWidth, 1, 0,
            state->scrollPosition, state->viewportLines, state);
        if (state->lineCount > state->viewportLines) {
            state->scrollMaximum =
                state->lineCount - state->viewportLines;
        } else {
            state->scrollMaximum = 0;
            state->scrollUpEnabled = 0;
            state->scrollDownEnabled = 0;
        }
    }
    if (state->lineCount > state->viewportLines) {
        operations->drawInnerPanel(operations->userData,
            panelX + 557, panelY + 192, 2, 12);
    }
    state->clipXMin = panelX + 19;
    state->clipXMax = panelX + BriefingTextColumns * 16 + 19;
    state->clipYMin = panelY + 171;
    state->clipYMax = panelY + 405;
    (void)operations->drawRichText(operations->userData,
        message->body, panelX + 32, panelY + 180,
        BriefingTextWidth, 0, 0, state->scrollPosition,
        state->viewportLines, state);
    state->clipXMin = 0;
    state->clipXMax = state->windowWidth;
    state->clipYMin = 0;
    state->clipYMax = state->windowHeight;
}

void BriefingWindowInput(uint8_t windowId, int32_t panelX,
    int32_t panelY, const BriefingWindowInputOperations *operations)
{
    if (operations->handleImageButtons(operations->userData,
            panelX + 564, panelY + 410,
            BriefingAcceptButton, 1) != 0) return;
    if (operations->handleImageButtons(operations->userData,
            panelX + 110, panelY + 416,
            BriefingDifficultyButtons, 2) != 0) return;
    if (windowId == BriefingWindowMain &&
        operations->campaignHasChoices(operations->userData) != 0 &&
        operations->handleImageButtons(operations->userData,
            panelX + 10, panelY + 412,
            BriefingBackButton, 1) != 0) return;
    operations->handleScroll(operations->userData);
}

void BriefingHandleInput(int32_t originX, int32_t originY,
    const BriefingInputOperations *operations)
{
    const int32_t x = originX + 560;
    const int32_t upY = originY + 168;
    const int32_t downY = originY + 382;

    operations->setScrollButtonTooltip(operations->userData, 0,
        x, upY, 12);
    if (operations->handleScrollButton(operations->userData, 0,
            x, upY) != 0) return;
    operations->setScrollButtonTooltip(operations->userData, 1,
        x, downY, 13);
    if (operations->handleScrollButton(operations->userData, 1,
            x, downY) == 0) {
        operations->handleScrollbar(operations->userData);
    }
}
