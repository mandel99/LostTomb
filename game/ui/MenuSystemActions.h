#pragma once

#include "ui/SettingsActions.h"

/* The DWORD cells Restart clears, named after their other native readers. */
typedef struct MenuRestartSlots {
    uint32_t sweepCountdown; /* 0x0078D7B0 */
    uint32_t frogPlagueCountdown; /* 0x0078D7A8 */
    uint32_t pyramidCountdown; /* 0x0078D7A4 */
    uint32_t hailCountdown; /* 0x0078D7A0 */
    uint32_t constructionTool; /* 0x006059E8 */
    uint32_t buildingToolPending; /* 0x00BC9694 */
    uint32_t cityOverlay; /* 0x00E94E0C */
    uint32_t previousCityOverlay; /* 0x00E94E10 */
} MenuRestartSlots;

typedef struct MenuSystemState {
    SettingsActionState *ui;
    uint32_t menuRefreshRequested; /* 0x0070571C */
    uint16_t *tooltipsLabelPrimary; /* 0x005C9022, city menu */
    uint16_t *tooltipsLabelSecondary; /* 0x005C9062, editor menu */
    uint16_t *warningsLabel; /* 0x005C9032 */
    uint16_t *autosaveLabel; /* 0x005C8FF2 */
    uint16_t *pyramidLabel; /* 0x005C9002 */
    uint16_t *classicalNamesLabel; /* 0x005C8FD2 */
    MenuRestartSlots restart;
    uint32_t editorMode; /* 0x00605A3C */
    uint8_t entryMode; /* 0x007027B4 */
    uint32_t soundReady; /* 0x00F55B88 */
    uint32_t fileSelectionState; /* 0x00E20998 */
    uint8_t mapSelectionActive; /* 0x00D3B1C0 */
    uint32_t fileDialogLatch; /* 0x00F53F2C */
    const char *openOperation; /* 0x005761D8 "open" */
    const char *editorGuideFilename; /* 0x005761E0 */
    void *userData;
    void (*showHelp)(void *userData, int32_t id, int32_t arg2,
        int32_t arg3); /* 0x004C5BF0 */
    /* ShowWindow, IAT 0x0056F178 */
    int32_t (*showWindow)(void *userData, uintptr_t window, int32_t command);
    /* ShellExecuteA, IAT 0x0056F16C */
    uintptr_t (*shellExecute)(void *userData, uintptr_t window,
        const char *operation, const char *filename, const char *parameters,
        const char *directory, int32_t show);
    void (*resetMissionRecords)(void *userData); /* 0x004D3C40 */
    void (*openPlayerSelection)(void *userData); /* 0x00516BB0 */
    void (*openSelectedPlayerMenu)(void *userData); /* 0x00516990 */
    void (*showMainMenuWindow)(void *userData); /* 0x004CB6A0 */
    void (*initializeFileSelector)(void *userData,
        uint8_t maps); /* 0x004CDFF0 */
    int32_t *newMapSize; /* 0x00605A18 */
    const int32_t *mapRegion; /* 0x00BCA2B8 */
    void (*openSelectList)(void *userData, int32_t x, int32_t y, /* 0x00403C00 */
        int32_t count, int32_t group, int32_t textBase, uint8_t *target8,
        int16_t *target16, int32_t *target32, int32_t use, int32_t targetKind,
        uint8_t keepItems, void *onChoose, uint8_t inEditor, int32_t rows,
        int32_t heading);
    void (*saveRegionBitmap)(void *userData, int32_t region); /* 0x004DE2C0 */
    void (*noOperation)(void *userData); /* 0x0051F780 */
} MenuSystemState;

void MenuRequestEscape(MenuSystemState *state);
void MenuHelp(MenuSystemState *state);
void MenuAbout(MenuSystemState *state);
void MenuOpenEditorGuide(MenuSystemState *state);
void MenuRestart(MenuSystemState *state);
void MenuSaveRegionBitmap(MenuSystemState *state); /* 0x00403580 */
void MenuNewMapOpen(MenuSystemState *state); /* 0x00409540 */
void MenuCustomMapsOpen(MenuSystemState *state);
void MenuCycleTooltips(MenuSystemState *state);
void MenuToggleWarnings(MenuSystemState *state);
void MenuToggleAutosave(MenuSystemState *state);
void MenuTogglePyramidSpeedup(MenuSystemState *state);
void MenuToggleClassicalNames(MenuSystemState *state);
