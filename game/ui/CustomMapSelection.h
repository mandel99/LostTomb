#pragma once

#include "runtime/FileList.h"
#include "runtime/FileListIndex.h"
#include "runtime/FilePathState.h"
#include "scenario/CampaignFile.h"
#include "scenario/ScenarioPreview.h"

enum { CustomMapVisibleRows = 15 };

typedef struct NativeImageButton {
    uint8_t bytes[0x24];
} NativeImageButton;

typedef struct NativeGenericButton {
    uint8_t bytes[0x1c];
} NativeGenericButton;

typedef struct MapSelectionNativeButtonLayout {
    NativeImageButton customImageButtons[4];
    NativeImageButton campaignImageButtons[4];
    NativeGenericButton kindToggle;
    int32_t unreadAfterToggle;
    NativeImageButton difficultyButtons[2];
    NativeGenericButton customListButtons[15];
    int32_t unreadAfterCustomList;
    NativeGenericButton campaignListButtons[15];
    int32_t unreadAfterCampaignList;
} MapSelectionNativeButtonLayout;

typedef struct CustomMapSelectionState {
    FileList *files; /* 0x00704C00 */
    /* The built-in entry switch (the campaign mode 0x00704DB0) and count
       (the campaign's mission names 0x00700994) 0x0041DF70 reads. */
    const FileListIndexContext *fileIndex;
    /* The loaded campaign (native 0x006FDD08): a campaign row names the
       mission at its mission ID in missionNames (0x006FF60C). */
    const Campaign *campaign; /* 0x006FDD08 */
    /* The file count copied at each load. */
    int32_t fileCount; /* 0x00704DB4 */
    int32_t selectedFile; /* 0x00704DBC */
    int32_t firstVisibleFile; /* 0x00704DB8 */
    int32_t visibleRows;
    int32_t mapList; /* 0x00704DB0, MapSelectionList */
    /* The stored extension the custom map path appends. */
    FilePathState *filePaths; /* 0x00E38AEC */
    /* The selected campaign mission, a signed byte natively. */
    int8_t warningTextId; /* 0x00E38EA8 */
    char selectedName[64]; /* 0x00E37078 */
    /* Native: the 100 DWORDs after the file list, where 0x0041DF70 stores
       the campaign's mission indexes (at the list + 0x1C). */
    int32_t *missionIds; /* 0x00704C1C */
    ScenarioPreview preview;
    int32_t previewInvasionCount;
    int32_t previewCurrentEvent;
    uint8_t previewInvasionSearch;
    uint8_t showFlagA; /* 0x00D3B1B3 */
    uint8_t showFlagB; /* 0x00D3B1C0 */
} CustomMapSelectionState;

typedef struct MapSelectionOperations {
    void *userData;
    int32_t (*loadCustomMap)(void *userData, const char *path,
                              int32_t mode); /* 0x004D5820 */
    int32_t (*loadCampaignMission)(void *userData, int32_t packageIndex,
                                    int32_t skipInitialize); /* 0x004D58B0 */
    /* The stream close 0x0055F561 of channel 0 on the sound device. */
    void (*playRestoreSound)(void *userData); /* 0x0055F561 */
    void (*prepareStart)(void *userData, int32_t value); /* 0x0051F780 */
    void (*loadSelectedScenario)(void *userData, const char *name,
                                  int32_t campaignKind); /* 0x005405B0 */
    void (*enterCampaign)(void *userData); /* 0x004181E0 */
    void (*refreshDifficultyA)(void *userData); /* 0x00540C90 */
    void (*refreshDifficultyB)(void *userData); /* 0x00540ED0 */
    void (*refreshDifficultyC)(void *userData); /* 0x00541160 */
    void (*reloadMapAssets)(void *userData); /* 0x004BC720 */
    /* The percentage adjustment 0x004CDE40. */
    int32_t (*adjustValue)(void *userData, int32_t value,
                           int32_t difficultyValue); /* 0x004CDE40 */
} MapSelectionOperations;

typedef struct MapSelectionStartState {
    uint8_t *gameIsReplay; /* 0x007027B4 */
    uint8_t *currentWindowId; /* 0x00E38DDA */
    uint8_t *transitionMode; /* 0x00E38DD6 */
    uint8_t *redrawRequested; /* 0x00E38DCA */
} MapSelectionStartState;

typedef struct MapSelectionBackOperations {
    void *userData;
    void (*showMainMenu)(void *userData); /* 0x004CB6A0 */
} MapSelectionBackOperations;

/* Native 0x0041F810: loads the pattern, or in campaign mode the mission
   indexes, through 0x0041DF70 into the list, copies its count, and in
   custom-map mode cuts each name at its extension and sorts the list. */
void MapSelectionLoad(
    CustomMapSelectionState *state, const char *pattern);

/* Complete typed C translation of native 0x0041F870, including the retained
   selected index and initial 0x0041F670 activation. The selected index
   passes through the button parameter cell, which the activation reads. */
void MapSelectionShow(
    CustomMapSelectionState *state, const Campaign *campaign,
    const MapSelectionOperations *operations,
    uint8_t *currentWindowId, uint8_t *redrawRequested,
    int32_t *buttonParameter);

/* Complete typed C translations of native 0x0041DFC0, 0x0041DFE0 and
   0x0041E010 for the clean list representation. */
int32_t MapSelectionEntryMission(
    const CustomMapSelectionState *state, int32_t index);
int32_t MapSelectionEntryKind(
    const CustomMapSelectionState *state, int32_t index);
const char *MapSelectionEntryName(
    const CustomMapSelectionState *state, int32_t index);

/* Complete typed C translations of native 0x0041E140, 0x0041E170 and
   0x0041F210. */
int32_t MapSelectionDifficultyButtonsVisible(
    int32_t returnsToFrontMenu, int32_t mapList,
    int32_t mapMode);
int32_t MapSelectionImageButtonCount(
    const CustomMapSelectionState *state);
int32_t MapSelectionGenericButtonCount(int32_t mapList);
const NativeImageButton *MapSelectionRowButtons(
    const MapSelectionNativeButtonLayout *layout,
    int32_t mapList);
const NativeGenericButton *MapSelectionToggleButtons(
    const MapSelectionNativeButtonLayout *layout);
const NativeImageButton *MapSelectionImageButtons(
    const MapSelectionNativeButtonLayout *layout);
const NativeGenericButton *MapSelectionButtons(
    const MapSelectionNativeButtonLayout *layout,
    int32_t mapList);

/* Complete typed C translation of native 0x0041F670. */
void MapSelectionActivate(
    CustomMapSelectionState *state, int32_t visibleRow,
    const MapSelectionOperations *operations,
    uint8_t *redrawRequested);

/* Complete typed C translation of native 0x0041F5C0. */
void MapSelectionStart(
    const CustomMapSelectionState *selection,
    const MapSelectionOperations *operations,
    const MapSelectionStartState *state);

/* Complete typed C translation of native 0x0041F650. */
void MapSelectionBack(
    int32_t returnsToFrontMenu, uint8_t *currentWindowId,
    uint8_t *redrawRequested,
    const MapSelectionBackOperations *operations);

/* Complete typed C translation of native 0x0041E0E0. */
void MapSelectionToggleMode(uint32_t *mapMode,
                                       uint8_t *redrawRequested);

/* Complete typed C translation of native 0x00402E50. */
void MapSelectionAdjustDifficulty(
    int32_t decrement, int32_t *difficulty, uint8_t currentWindowId,
    int32_t scenarioValue, const int32_t difficultyValues[5],
    int32_t *playerValue, uint8_t *redrawRequested,
    const MapSelectionOperations *operations);

/* Selected-list-index calculation used by the 0x0041F670 row callback. */
int32_t CustomMapSelectionSelectVisible(
    CustomMapSelectionState *state, int32_t visibleRow);

/* Host arrow helper over the C list state; direction 0 is up, 1 is down.
   Returns nonzero when the first visible file changed. */
int32_t CustomMapSelectionScroll(
    CustomMapSelectionState *state, int32_t direction);

/* Native cells of the map selection arrow callback 0x0041F460. */
typedef struct MapSelectionScrollCells {
    const int32_t *fileCount; /* 0x00704DB4 */
    /* 1 lists the campaign missions in 13 rows, otherwise 15 rows. */
    const int32_t *mapList; /* 0x00704DB0 */
    int32_t *firstVisibleFile; /* 0x00704DB8 */
    /* 0 scrolls up, 1 scrolls down; any other value only redraws. */
    const uint32_t *buttonParameter; /* 0x00D3B198 */
    uint8_t *redrawRequested; /* 0x00E38DCA */
} MapSelectionScrollCells;

/* Complete C translation of the native arrow callback 0x0041F460. */
void MapSelectionScrollButton(
    const MapSelectionScrollCells *cells);

/* Host helper over the C list state: the thumb position arithmetic of
   0x0041E1B0. Returns zero when no thumb is drawn. */
int32_t MapSelectionScrollThumbOffset(
    const CustomMapSelectionState *state, int32_t *offset);

/* Native cells of the scrollbar thumb draw 0x0041E1B0. */
typedef struct MapSelectionThumbContext {
    const int32_t *fileCount; /* 0x00704DB4 */
    /* 1 lists the campaign missions in 13 rows, otherwise 15 rows. */
    const int32_t *mapList; /* 0x00704DB0 */
    const int32_t *firstVisibleFile; /* 0x00704DB8 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *panelButtonImages; /* 0x00F56494 */
    void *userData;
    /* The image draw 0x0053E590 on the screen object 0x00F55BB0. */
    void (*drawImage)(void *userData, int32_t imageId, int32_t x,
                       int32_t y); /* 0x0053E590 */
} MapSelectionThumbContext;

/* Complete C translation of native 0x0041E1B0: draws the list scrollbar
   thumb when the list has more files than rows. */
void MapSelectionDrawScrollThumb(
    const MapSelectionThumbContext *context);

/* Native scrollbar callback 0x0041F4D0, for custom-map mode (0). */
int32_t CustomMapSelectionDragScrollbar(
    CustomMapSelectionState *state, int32_t mouseX, int32_t mouseY,
    int32_t originX, int32_t originY);
