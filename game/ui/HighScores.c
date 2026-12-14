#include "ui/HighScores.h"
#include "ui/WindowIds.h"

#include <stddef.h>

enum {
    HighScoreGroup = 296,
    DifficultyGroup = 153,
    BottomGroup = 13,
    ColorDefault = 0,
    ScrollTrackLength = 257,
    ScrollButtonX = 576,
    ScrollUpY = 96,
    ScrollDownY = 424,
    ScrollButtonSize = 34,
    CampaignMissionNamesAddress = 0x006FF60Cu,
    CampaignMissionCountAddress = 0x00700994u
};

/* Native helpers 0x004CDE60/0x004CDE40 only receive bounded nonnegative
   high-score values here, so their signed IDIV paths reduce to these forms. */
static int32_t ScalePercent(int32_t value, int32_t denominator)
{
    return denominator == 0 ? 0 : value * 100 / denominator;
}

static int32_t AdjustPercent(int32_t value, int32_t percentage)
{
    return value * percentage / 100;
}

_Static_assert(sizeof(HighScoreRecord) == 0x4c,
    "native high-score record size");
_Static_assert(sizeof(HighScoreRecord) * HighScoreCapacity ==
    0x1db0,
    "native high-score table size");
_Static_assert(offsetof(Campaign, missionNames) == 0x1904 &&
    offsetof(Campaign, missionNameCount) == 0x2c8c,
    "native high-score mission catalog offsets");
_Static_assert(CampaignMissionNamesAddress + offsetof(Campaign, missionNameCount) -
    offsetof(Campaign, missionNames) == CampaignMissionCountAddress,
    "native high-score mission count address");

void HighScoresBindCampaign(HighScoresState *state,
    const Campaign *campaign)
{
    state->missionNames = campaign->missionNames;
    state->recordCount = campaign->missionNameCount;
}

static int32_t ClampedRecordCount(const HighScoresState *state)
{
    if (state->recordCount < 0) return 0;
    if (state->recordCount > HighScoreCapacity) {
        return HighScoreCapacity;
    }
    return state->recordCount;
}

static int32_t Contains(int32_t x, int32_t y, int32_t left, int32_t top,
    int32_t width, int32_t height)
{
    return left <= x && x < left + width && top <= y && y < top + height;
}

int32_t HighScoresRead(HighScoresState *state,
    const HighScoresOperations *operations, const char *path)
{
    return operations->readRecords(operations->userData, path,
        state->records,
        sizeof(*state->records) * HighScoreCapacity) != 0;
}

int32_t HighScoresLoad(HighScoresState *state,
    const HighScoresOperations *operations, const char *path)
{
    int32_t index;

    state->validCount = 0;
    if (HighScoresRead(state, operations, path) == 0) return 0;
    for (index = 0; index < ClampedRecordCount(state); ++index) {
        if (state->records[index].valid != 0) ++state->validCount;
    }
    return 1;
}

void HighScoresScrollButton(HighScoresState *state,
    int32_t action)
{
    if (state->validCount <= HighScoreVisibleRows) return;
    if (action == 0) {
        if (state->firstVisible <= 0) return;
        --state->firstVisible;
        *state->redrawRequest = 2;
        return;
    }
    if (action != 1) {
        /* Native 0x004C542E: any other action still requests a redraw. */
        *state->redrawRequest = 2;
        return;
    }
    if (state->firstVisible + HighScoreVisibleRows >=
            state->validCount) {
        return;
    }
    ++state->firstVisible;
    *state->redrawRequest = 2;
}

void HighScoresDrawScrollThumb(
    const HighScoresState *state,
    const HighScoresOperations *operations)
{
    int32_t percent;
    int32_t y;

    if (state->validCount <= HighScoreVisibleRows) return;
    if (state->firstVisible <= 0) {
        percent = 0;
    } else if (state->firstVisible + HighScoreVisibleRows <
            state->validCount) {
        percent = ScalePercent(state->firstVisible,
            state->validCount - HighScoreVisibleRows);
    } else {
        percent = 100;
    }
    y = AdjustPercent(ScrollTrackLength, percent);
    operations->drawSprite(operations->userData,
        state->panelImageBase + 39, state->originX + 584,
        state->originY + 130 + y);
}

void HighScoresDrawRows(const HighScoresState *state,
    const HighScoresOperations *operations)
{
    int32_t row;
    int32_t pixels = 0;
    const int32_t count = ClampedRecordCount(state);

    if (state->validCount == 0) {
        operations->drawLanguage(operations->userData,
            HighScoreGroup, 6, state->originX + 48,
            state->originY + 104, state->emptyFont, ColorDefault);
        return;
    }
    for (row = 0; row < count; ++row) {
        const int32_t index = state->firstVisible + row;
        /* The native indexes the 100-record table without a count bound. */
        if (index < 0 || index >= HighScoreCapacity) break;
        if (state->records[index].valid != 0 &&
            state->missionNames != NULL) {
            operations->drawText(operations->userData,
                state->missionNames[index], state->originX + 48,
                state->originY + 104 + pixels, state->smallFont,
                ColorDefault);
            /* The label draws from a zeroed text cursor; the family name
               follows at the cursor the label advanced. */
            *state->textCursorX = 0;
            (void)operations->drawLanguage(operations->userData,
                HighScoreGroup, 5, state->originX + 224,
                state->originY + 104 + pixels, state->smallFont,
                ColorDefault);
            operations->drawText(operations->userData,
                state->records[index].family,
                *state->textCursorX + state->originX + 224,
                state->originY + 104 + pixels, state->smallFont,
                ColorDefault);
            operations->drawLanguage(operations->userData,
                DifficultyGroup, state->records[index].difficulty + 1,
                state->originX + 368, state->originY + 104 + pixels,
                state->smallFont, ColorDefault);
            operations->drawNumber(operations->userData,
                state->records[index].score, 0x40, state->scoreSuffix,
                state->originX + 512,
                state->originY + 104 + pixels, state->smallFont,
                ColorDefault);
            pixels += 16;
        }
        if (pixels >= 320) return;
    }
}

void HighScoresDrawBackground(HighScoresState *state,
    const HighScoresOperations *operations)
{
    static const int32_t columnX[4] = {80, 224, 368, 512};
    int32_t column;

    operations->drawPanel(operations->userData, state->originX,
        state->originY, 40, 30);
    operations->drawInnerPanel(operations->userData,
        state->originX + 32, state->originY + 96, 34, 22);
    operations->drawCenteredLanguage(operations->userData,
        HighScoreGroup, 0, state->originX + 20, state->originY + 32,
        608, state->titleFont, ColorDefault);
    operations->drawInnerPanel(operations->userData,
        state->originX + 579, state->originY + 123, 2, 19);
    for (column = 0; column < 4; ++column) {
        operations->drawLanguage(operations->userData,
            HighScoreGroup, column + 1, state->originX + columnX[column],
            state->originY + 80, state->normalFont, ColorDefault);
    }
    HighScoresDrawRows(state, operations);
    HighScoresDrawScrollThumb(state, operations);
    operations->drawCenteredLanguage(operations->userData,
        BottomGroup, 1, state->originX + 20, state->originY + 452,
        608, state->normalFont, ColorDefault);
    *state->redrawRequest = 1;
}

void HighScoresDrawForeground(const HighScoresState *state,
    const HighScoresOperations *operations)
{
    operations->drawSprite(operations->userData,
        state->scrollButtonImageBase + 8 +
            (state->focusedButton == 1),
        state->originX + ScrollButtonX,
        state->originY + ScrollUpY);
    operations->drawSprite(operations->userData,
        state->scrollButtonImageBase + 12 +
            (state->focusedButton == 2),
        state->originX + ScrollButtonX,
        state->originY + ScrollDownY);
}

int32_t HighScoresDragScrollbar(HighScoresState *state,
    const HighScoresInput *input)
{
    int32_t y;
    int32_t percent;

    if (state->validCount <= HighScoreVisibleRows ||
        input->leftDown == 0) {
        return 0;
    }
    if (input->cursorX < state->originX + 568 ||
        input->cursorX > state->originX + 600 ||
        input->cursorY < state->originY + 128 ||
        input->cursorY > state->originY + 401) {
        return 0;
    }
    y = input->cursorY - state->originY - 128;
    if (y > ScrollTrackLength) y = ScrollTrackLength;
    percent = ScalePercent(y, ScrollTrackLength);
    state->firstVisible = AdjustPercent(
        state->validCount - HighScoreVisibleRows,
        percent);
    *state->redrawRequest = 2;
    return 1;
}

int32_t HighScoresHandleInput(HighScoresState *state,
    const HighScoresInput *input)
{
    int32_t focused = 0;
    if (Contains(input->cursorX, input->cursorY,
            state->originX + ScrollButtonX,
            state->originY + ScrollUpY,
            ScrollButtonSize, ScrollButtonSize)) {
        focused = 1;
    } else if (Contains(input->cursorX, input->cursorY,
            state->originX + ScrollButtonX,
            state->originY + ScrollDownY,
            ScrollButtonSize, ScrollButtonSize)) {
        focused = 2;
    }
    if (focused != state->focusedButton) {
        state->focusedButton = focused;
        *state->redrawRequest = 2;
    }
    if (input->rightReleased != 0) {
        *state->currentWindowId = WindowFrontMenu;
        *state->redrawRequest = 1;
        return 1;
    }
    if (HighScoresDragScrollbar(state, input) != 0) return 1;
    if (input->leftPressed == 0) return 0;
    if (Contains(input->cursorX, input->cursorY,
            state->originX + ScrollButtonX,
            state->originY + ScrollUpY,
            ScrollButtonSize, ScrollButtonSize)) {
        HighScoresScrollButton(state, 0);
        return 1;
    }
    if (Contains(input->cursorX, input->cursorY,
            state->originX + ScrollButtonX,
            state->originY + ScrollDownY,
            ScrollButtonSize, ScrollButtonSize)) {
        HighScoresScrollButton(state, 1);
        return 1;
    }
    return 0;
}
