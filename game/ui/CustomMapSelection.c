#include "ui/CustomMapSelection.h"
#include "ui/MenuModeIds.h"
#include "ui/WindowIds.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "core/MemoryFill.h"
#include "core/MemoryStrings.h"
#include "runtime/FileExtensionOperations.h"

#include <stddef.h>
#include <string.h>
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(NativeImageButton) == 0x24 &&
    sizeof(NativeGenericButton) == 0x1c &&
    offsetof(MapSelectionNativeButtonLayout,
        campaignImageButtons) == 0x90 &&
    offsetof(MapSelectionNativeButtonLayout, kindToggle) == 0x120 &&
    offsetof(MapSelectionNativeButtonLayout,
        difficultyButtons) == 0x140 &&
    offsetof(MapSelectionNativeButtonLayout,
        customListButtons) == 0x188 &&
    offsetof(MapSelectionNativeButtonLayout,
        campaignListButtons) == 0x330,
    "native map-selection button table layout");

static const char customMapPattern[] = "maps\\*.map";

static void CopyString(char *destination, const char *source)
{
    while ((*destination++ = *source++) != '\0') { }
}

static void RemoveExtension(char *text)
{
    while (*text != '\0') {
        if (*text == '.') {
            *text = '\0';
            return;
        }
        ++text;
    }
}

/* A separate call, as native 0x0041F870 calls 0x0041F810. */
__declspec(noinline) void MapSelectionLoad(
    CustomMapSelectionState *state, const char *pattern)
{
    (void)FileListLoadOrIndex(state->fileIndex, state->files,
        pattern, 0);
    state->fileCount = state->files->count;
    if (state->mapList != MapSelectionListCustomMaps) {
        return;
    }
    for (int32_t index = 0; index < state->fileCount; ++index) {
        FileRemoveExtension(
            (char *)MapSelectionEntryName(state, index));
    }
    FileListSortWithCompare(state->files,
        FileListCompareCaseInsensitive);
}

void MapSelectionShow(
    CustomMapSelectionState *state, const Campaign *campaign,
    const MapSelectionOperations *operations,
    uint8_t *currentWindowId, uint8_t *redrawRequested,
    int32_t *buttonParameter)
{
    (void)campaign;
    *currentWindowId = WindowMapSelection;
    MapSelectionLoad(state, customMapPattern);
    state->showFlagA = 0;
    state->firstVisibleFile = 0;
    state->showFlagB = 1;
    *buttonParameter = state->selectedFile;
    MapSelectionActivate(state, *buttonParameter,
        operations, redrawRequested);
    *redrawRequested = 1;
}

int32_t MapSelectionEntryMission(
    const CustomMapSelectionState *state, int32_t index)
{
    if (index < 0 || index >= state->files->count) return -1;
    return state->missionIds[index];
}

int32_t MapSelectionEntryKind(
    const CustomMapSelectionState *state, int32_t index)
{
    if (index < 0 || index >= state->files->count) return 3;
    return state->mapList != MapSelectionListCustomMaps;
}

const char *MapSelectionEntryName(
    const CustomMapSelectionState *state, int32_t index)
{
    if (index < 0 || index >= state->files->count) return NULL;
    if (state->mapList == MapSelectionListCustomMaps) {
        return state->files->strings + state->files->offsets[index];
    }
    return state->campaign->missionNames[state->missionIds[index]];
}

int32_t MapSelectionDifficultyButtonsVisible(
    int32_t returnsToFrontMenu, int32_t mapList,
    int32_t mapMode)
{
    return returnsToFrontMenu != 1 &&
        (mapList != MapSelectionListCampaignMissions ||
            mapMode != MapSelectionInfoPriorResults);
}

int32_t MapSelectionImageButtonCount(
    const CustomMapSelectionState *state)
{
    return 3 + (MapSelectionEntryKind(
        state, state->selectedFile) != 2);
}

int32_t MapSelectionGenericButtonCount(int32_t mapList)
{
    return mapList == MapSelectionListCampaignMissions ? 17 : 15;
}

/* Complete C translation of Pharaoh.exe 0x0041E100. */
const NativeImageButton *MapSelectionRowButtons(
    const MapSelectionNativeButtonLayout *layout,
    int32_t mapList)
{
    return mapList == MapSelectionListCampaignMissions ?
        layout->campaignImageButtons :
        layout->customImageButtons;
}

/* Complete C translation of Pharaoh.exe 0x0041E120. */
const NativeGenericButton *MapSelectionToggleButtons(
    const MapSelectionNativeButtonLayout *layout)
{
    return &layout->kindToggle;
}

/* Complete C translation of Pharaoh.exe 0x0041E130. */
const NativeImageButton *MapSelectionImageButtons(
    const MapSelectionNativeButtonLayout *layout)
{
    return layout->difficultyButtons;
}

/* Complete C translation of Pharaoh.exe 0x0041E190. */
const NativeGenericButton *MapSelectionButtons(
    const MapSelectionNativeButtonLayout *layout,
    int32_t mapList)
{
    return mapList == MapSelectionListCampaignMissions ?
        layout->campaignListButtons :
        layout->customListButtons;
}

void MapSelectionActivate(
    CustomMapSelectionState *state, int32_t visibleRow,
    const MapSelectionOperations *operations,
    uint8_t *redrawRequested)
{
    static const char mapExtension[3] = { 'm', 'a', 'p' };
    char path[100];
    const char *name;
    int32_t kind;
    int32_t selected;

    if (visibleRow >= state->fileCount) return;
    selected = visibleRow + state->firstVisibleFile;
    state->selectedFile = selected;
    name = MapSelectionEntryName(state, selected);
    if (name == NULL) return;

    /* The native destination is 64 bytes and relies on the file-list name
       capacity. Preserve that caller precondition instead of truncating. */
    MemoryFillBytes((uint32_t *)(void *)state->selectedName,
        sizeof(state->selectedName), 0);
    CopyString(state->selectedName, name);
    FileRemoveExtension(state->selectedName);
    kind = MapSelectionEntryKind(state, selected);
    if (kind == 0) {
        MemoryCopyForward((const unsigned char *)mapExtension,
            (unsigned char *)state->filePaths->extension, 3);
        FileAppendExtension(state->filePaths, state->selectedName);
        CopyString(path, "maps\\");
        CopyString(path + strlen(path), state->selectedName);
        (void)operations->loadCustomMap(operations->userData, path, 1);
        FileRemoveExtension(state->selectedName);
        *redrawRequested = 1;
        return;
    }
    if (kind < 0 || kind > 2) return;
    /* The native keeps the mission in the byte 0x00E38EA8 around the load. */
    state->warningTextId =
        (int8_t)MapSelectionEntryMission(state, selected);
    (void)operations->loadCampaignMission(operations->userData, 0, 1);
    CopyString(state->selectedName, name);
    FileRemoveExtension(state->selectedName);
    *redrawRequested = 1;
}

void MapSelectionStart(
    const CustomMapSelectionState *selection,
    const MapSelectionOperations *operations,
    const MapSelectionStartState *state)
{
    const int32_t kind = MapSelectionEntryKind(selection,
        selection->selectedFile);

    operations->playRestoreSound(operations->userData);
    if (kind > 1) return;
    *state->gameIsReplay = kind != 0 ? 3 : 0;
    operations->prepareStart(operations->userData, 1);
    operations->loadSelectedScenario(operations->userData,
        selection->selectedName, kind);
    if (*state->gameIsReplay == 3) {
        operations->enterCampaign(operations->userData);
    } else {
        *state->currentWindowId = WindowCity;
        *state->transitionMode = 2;
    }
    *state->redrawRequested = 1;
}

void MapSelectionBack(
    int32_t returnsToFrontMenu, uint8_t *currentWindowId,
    uint8_t *redrawRequested,
    const MapSelectionBackOperations *operations)
{
    if (returnsToFrontMenu != 0) {
        *currentWindowId = WindowFrontMenu;
        *redrawRequested = 1;
        return;
    }
    operations->showMainMenu(operations->userData);
}

void MapSelectionToggleMode(uint32_t *mapMode,
    uint8_t *redrawRequested)
{
    *redrawRequested = 1;
    *mapMode = (*mapMode != MapSelectionInfoObjectives) +
        MapSelectionInfoPriorResults;
}

void MapSelectionAdjustDifficulty(
    int32_t decrement, int32_t *difficulty, uint8_t currentWindowId,
    int32_t scenarioValue, const int32_t difficultyValues[5],
    int32_t *playerValue, uint8_t *redrawRequested,
    const MapSelectionOperations *operations)
{
    int32_t next = decrement != 0 ? *difficulty - 1 : *difficulty + 1;
    if (next < 0) next = 0;
    else if (next >= 5) next = 4;
    *difficulty = next;

    operations->refreshDifficultyA(operations->userData);
    operations->refreshDifficultyB(operations->userData);
    operations->refreshDifficultyC(operations->userData);
    operations->reloadMapAssets(operations->userData);
    if (currentWindowId == WindowMissionBriefing) {
        *playerValue = operations->adjustValue(operations->userData,
            scenarioValue, difficultyValues[next]);
    }
    *redrawRequested = 1;
}

int32_t CustomMapSelectionSelectVisible(
    CustomMapSelectionState *state, int32_t visibleRow)
{
    const int32_t selected = state->firstVisibleFile + visibleRow;

    if (visibleRow < 0 || visibleRow >= state->visibleRows ||
        selected < 0 || selected >= state->files->count) {
        return 0;
    }
    state->selectedFile = selected;
    return 1;
}

int32_t CustomMapSelectionScroll(
    CustomMapSelectionState *state, int32_t direction)
{
    const int32_t count = state->files->count;
    const int32_t previous = state->firstVisibleFile;

    if (count > state->visibleRows) {
        if (direction == 0 && previous > 0) {
            state->firstVisibleFile = previous - 1;
        } else if (direction == 1 &&
                previous + state->visibleRows < count) {
            state->firstVisibleFile = previous + 1;
        }
    }
    return state->firstVisibleFile != previous;
}

enum {
    MapSelectionCampaignRows = 13,
    MapSelectionCustomRows = 15
};

void MapSelectionScrollButton(
    const MapSelectionScrollCells *cells)
{
    const int32_t count = *cells->fileCount;
    const int32_t rows = *cells->mapList == MapSelectionListCampaignMissions ?
        MapSelectionCampaignRows : MapSelectionCustomRows;
    const uint32_t direction = *cells->buttonParameter;
    if (count <= rows) return;
    if (direction == WalkerDirectionTop) {
        const int32_t first = *cells->firstVisibleFile;
        if (first <= 0) return;
        *cells->redrawRequested = 1;
        *cells->firstVisibleFile = first - 1;
        return;
    }
    if (direction == WalkerDirectionTopRight) {
        const int32_t last = (int32_t)((uint32_t)*cells->firstVisibleFile +
            (uint32_t)rows);
        if (last >= count) return;
        *cells->firstVisibleFile =
            (int32_t)((uint32_t)*cells->firstVisibleFile + 1u);
    }
    *cells->redrawRequested = 1;
}

int32_t MapSelectionScrollThumbOffset(
    const CustomMapSelectionState *state, int32_t *offset)
{
    const int32_t remaining = state->files->count - state->visibleRows;
    int32_t percent;
    if (remaining <= 0) return 0;
    if (state->firstVisibleFile < 1) percent = 0;
    else if (state->firstVisibleFile + state->visibleRows <
             state->files->count) {
        percent = state->firstVisibleFile * 100 / remaining;
    } else percent = 100;
    *offset = (state->visibleRows * 16 - 0x4c) * percent / 100;
    return 1;
}

void MapSelectionDrawScrollThumb(
    const MapSelectionThumbContext *context)
{
    enum { ThumbImage = 0x27, ThumbX = 0x121, ThumbInset = 0x19 };
    const int32_t rows = *context->mapList == MapSelectionListCampaignMissions ? 13 : 15;
    const int32_t remaining = *context->fileCount - rows;
    const int32_t first = *context->firstVisibleFile;
    int32_t percent;
    if (remaining <= 0) return;
    if (first < 1) percent = 0;
    else if (first + rows >= *context->fileCount) percent = 100;
    else percent = ScaleValueToPercent(first, remaining).value;
    const int32_t trackTop = *context->mapList == MapSelectionListCampaignMissions ? 0xFC : 0xDC;
    const int32_t position = AdjustByPercentage(
        rows * 16 - 0x4c, percent);
    context->drawImage(context->userData,
        *context->panelButtonImages + ThumbImage,
        *context->originX + ThumbX,
        *context->originY + position + trackTop + ThumbInset);
}

int32_t CustomMapSelectionDragScrollbar(
    CustomMapSelectionState *state, int32_t mouseX, int32_t mouseY,
    int32_t originX, int32_t originY)
{
    enum {
        TrackLeft = 0x118,
        TrackRight = 0x138,
        TrackTop = 0xDC,
        TrackInset = 0x19
    };
    const int32_t count = state->files->count;
    const int32_t previous = state->firstVisibleFile;
    int32_t trackPosition;
    int32_t percentage;

    if (count <= state->visibleRows ||
        mouseX < originX + TrackLeft ||
        mouseX > originX + TrackRight) {
        return 0;
    }
    const int32_t verticalShift = state->visibleRows == 13 ? 32 : 0;
    const int32_t range = state->visibleRows * 16 - 0x4c;
    if (mouseY < originY + TrackTop + verticalShift + TrackInset ||
        mouseY > originY + TrackTop + verticalShift + 0x32 + range)
        return 0;
    trackPosition = mouseY - originY - TrackTop - verticalShift - TrackInset;
    if (trackPosition > range) trackPosition = range;
    percentage = trackPosition * 100 / range;
    state->firstVisibleFile = (count - state->visibleRows) *
        percentage / 100;
    return state->firstVisibleFile != previous;
}
