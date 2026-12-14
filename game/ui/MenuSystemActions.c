#include "ui/MenuSystemActions.h"
#include "ui/WindowIds.h"

#include <stddef.h>
#include "building/BuildingTypeIds.h"

_Static_assert(offsetof(SettingsFile, tooltips) == 0x54 &&
    offsetof(SettingsFile, warnings) == 0x69 &&
    offsetof(SettingsFile, pyramidSpeedup) == 0x6b &&
    offsetof(SettingsFile, autosave) == 0x94 &&
    offsetof(SettingsFile, classicalNames) == 0x230,
    "native menu option BYTE/DWORD offsets");

/* Complete hot-C owner of native 0x00402B90. */
void MenuRequestEscape(MenuSystemState *state)
{
    SettingsActionState *const ui = state->ui;
    (void)ui->postMessage(ui->platformContext, ui->windowHandle,
        0x100, 0x1b, 0);
}

/* Complete hot-C owners of native 0x004033F0 and 0x00403400. */
void MenuHelp(MenuSystemState *state)
{
    state->showHelp(state->userData, 10, 0, 0);
}

void MenuAbout(MenuSystemState *state)
{
    state->showHelp(state->userData, 0, 0, 0);
}

/* Complete hot-C owner of native 0x004034D0. HWND must be reloaded after
 * ShowWindow; the platform endpoint may update the live window binding. */
void MenuOpenEditorGuide(MenuSystemState *state)
{
    SettingsActionState *const ui = state->ui;
    (void)state->showWindow(state->userData, ui->windowHandle, 6);
    (void)state->shellExecute(state->userData, ui->windowHandle,
        state->openOperation, state->editorGuideFilename, 0, 0, 5);
}

/* Complete hot-C owner of native 0x004023A0. */
void MenuRestart(MenuSystemState *state)
{
    SettingsActionState *const ui = state->ui;
    /* Callbacks without a bound owner are skipped (the host logs them). */
    if (state->resetMissionRecords != NULL)
        state->resetMissionRecords(state->userData);
    const uint32_t editor = state->editorMode;
    state->restart.sweepCountdown = 0;
    state->restart.frogPlagueCountdown = 0;
    state->restart.pyramidCountdown = 0;
    state->restart.hailCountdown = 0;
    state->restart.constructionTool = BuildingNone;
    state->restart.buildingToolPending = 0;
    state->restart.cityOverlay = 0;
    state->restart.previousCityOverlay = 0;
    if (editor == 1) {
        ui->currentWindow = WindowFrontMenu;
        ui->redrawRequested = 1;
    } else {
        switch (state->entryMode) {
        case 1:
            if (state->openPlayerSelection != NULL)
                state->openPlayerSelection(state->userData);
            if (state->openSelectedPlayerMenu != NULL)
                state->openSelectedPlayerMenu(state->userData);
            break;
        case 0: case 2: case 3:
            if (state->showMainMenuWindow != NULL)
                state->showMainMenuWindow(state->userData);
            break;
        default:
            break;
        }
    }
    if (ui->settings->soundMusicEnabled && state->soundReady)
        (void)DigitalSoundStreamPlay(ui->sound,
            "audio\\music\\setup.mp3", 0, 0, ui->soundOperations);
}

/* Complete hot-C owner of native 0x00409580. Native 004CDFF0 does not read
 * its first DWORD parameter; its maps BYTE is retained by the endpoint. */
/* Complete C translation of native 0x00403580: writes the edited map back
   into its region of the map atlas. */
void MenuSaveRegionBitmap(MenuSystemState *state)
{
    state->saveRegionBitmap(state->userData, *state->mapRegion);
    state->noOperation(state->userData);
    state->ui->redrawRequested = 1;
}

/* Complete C translation of native 0x00409540: the seven map sizes of text
   group 33; choosing one resets the map (0x00403C00 use 2). */
void MenuNewMapOpen(MenuSystemState *state)
{
    state->openSelectList(state->userData, 50, 50, 7, 33, 0, NULL, NULL,
        state->newMapSize, 2, 4, 0, NULL, 0, -1, 0);
    state->ui->redrawRequested = 1;
}

void MenuCustomMapsOpen(MenuSystemState *state)
{
    state->initializeFileSelector(state->userData, 1);
    state->fileSelectionState = 0;
    state->ui->currentWindow = WindowMapFileDialog;
    state->mapSelectionActive = 1;
    state->fileDialogLatch = 0;
    state->ui->redrawRequested = 1;
}

/* Complete hot-C owner of native 0x00403410. */
void MenuCycleTooltips(MenuSystemState *state)
{
    SettingsFile *const settings = state->ui->settings;
    uint16_t entry;
    if (settings->tooltips == 2) {
        settings->tooltips = 0;
        entry = 2;
    } else if (settings->tooltips == 0) {
        settings->tooltips = 1;
        entry = 3;
    } else {
        settings->tooltips = 2;
        entry = 4;
    }
    *state->tooltipsLabelPrimary = entry;
    *state->tooltipsLabelSecondary = entry;
    state->menuRefreshRequested = 1;
}

/* Complete hot-C owner of native 0x00403490. */
void MenuToggleWarnings(MenuSystemState *state)
{
    SettingsFile *const settings = state->ui->settings;
    if (settings->warnings) {
        settings->warnings = 0;
        *state->warningsLabel = 5;
    } else {
        *state->warningsLabel = 6;
        settings->warnings = 1;
    }
    state->menuRefreshRequested = 1;
}

/* Complete hot-C owner of native 0x00403500. */
void MenuToggleAutosave(MenuSystemState *state)
{
    SettingsFile *const settings = state->ui->settings;
    if (settings->autosave) {
        settings->autosave = 0;
        *state->autosaveLabel = 9;
    } else {
        *state->autosaveLabel = 10;
        settings->autosave = 1;
    }
    state->menuRefreshRequested = 1;
}

/* Complete hot-C owner of native 0x00403540. */
void MenuTogglePyramidSpeedup(MenuSystemState *state)
{
    SettingsFile *const settings = state->ui->settings;
    if (settings->pyramidSpeedup) {
        settings->pyramidSpeedup = 0;
        *state->pyramidLabel = 4;
    } else {
        *state->pyramidLabel = 5;
        settings->pyramidSpeedup = 1;
    }
    state->menuRefreshRequested = 1;
}

/* Complete hot-C owner of native 0x0040C7D0. */
void MenuToggleClassicalNames(MenuSystemState *state)
{
    SettingsFile *const settings = state->ui->settings;
    if (settings->classicalNames) {
        settings->classicalNames = 0;
        *state->classicalNamesLabel = 7;
    } else {
        *state->classicalNamesLabel = 8;
        settings->classicalNames = 1;
    }
    state->menuRefreshRequested = 1;
}
