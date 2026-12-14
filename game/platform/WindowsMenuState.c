#include "core/NativeFunctionIds.h"
#include "platform/WindowsMenuState.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include "platform/WindowsStartupHost.h"
#include "platform/WindowsCityKeys.h"
#include "platform/WindowsGameInput.h"
#include "scenario/ScenarioMetadata.h"
#include "ui/MenuOptionReset.h"
#include "ui/WindowStateActions.h"
#include "platform/WindowsEditor.h"

/* Win32 PostMessageA endpoint for the native escape request (0x100, 0x1B). */
static int32_t PostHostMessage(void *platformContext, uintptr_t window,
    uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    (void)platformContext;
    /* Diagnostic: one line per posted menu message (escape from File). */
    WindowsDiagnosticLog("LostTomb: menu action posts a window message\n");
    return PostMessageA((HWND)window, message, wparam, lparam) != 0;
}

/* Copies the live host values an action reads into the state. */
static void SyncIn(WindowsMenuState *state)
{
    WindowsStartupHost *const host = state->host;
    state->settings.currentWindow = *state->currentWindow;
    state->settings.redrawRequested = host->graphics.redrawRequested;
    state->settings.buttonParameter = (uint32_t)host->buttonParameter;
    state->settings.windowHandle =
        (uintptr_t)host->windowStartup.window.window;
    state->menu.menuRefreshRequested = *state->keepOpen;
    state->menu.soundReady = (uint32_t)(host->sound.ready != 0);
    /* 0x00E38EF0, the Popup Messages flags the message policy 0x004E0F90
       reads, is the settings word that Pharaoh.inf keeps. */
    state->settings.savedOptionFlags = host->settings.messageFilter;
    if (state->labelAnimations != NULL) {
        state->settings.displayRedraw = (uint32_t)state->labelAnimations[2];
        state->settings.soundRedraw = (uint32_t)state->labelAnimations[3];
        state->settings.speedRedraw = (uint32_t)state->labelAnimations[4];
        state->settings.gameRedraw = (uint32_t)state->labelAnimations[15];
    }
}

/* Writes back the values an action changed. */
static void SyncOut(WindowsMenuState *state)
{
    WindowsStartupHost *const host = state->host;
    *state->currentWindow = state->settings.currentWindow;
    host->graphics.redrawRequested = state->settings.redrawRequested;
    *state->keepOpen = state->menu.menuRefreshRequested;
    host->settings.messageFilter = state->settings.savedOptionFlags;
    if (state->labelAnimations != NULL) {
        state->labelAnimations[2] = (int32_t)state->settings.displayRedraw;
        state->labelAnimations[3] = (int32_t)state->settings.soundRedraw;
        state->labelAnimations[4] = (int32_t)state->settings.speedRedraw;
        state->labelAnimations[15] = (int32_t)state->settings.gameRedraw;
    }
}

/* One diagnostic line per invoked row: what the owner did to the live window,
   the redraw request and the keep-open latch.  This is the in-process probe
   the row audit reads instead of screenshots. */
static void ReportRow(WindowsMenuState *state, const char *owner,
    uint8_t before)
{
    char line[160];
    (void)snprintf(line, sizeof(line),
        "LostTomb: menu row %s window %u -> %u redraw %u keep %u\n", owner,
        (unsigned)before, (unsigned)*state->currentWindow,
        (unsigned)state->host->graphics.redrawRequested,
        (unsigned)*state->keepOpen);
    WindowsDiagnosticLog(line);
}

/* Native 0x004C5BF0 is already hosted by the mission message channel.  Keep
   this adapter on the menu state so Help/About use the same live dialog
   buffers as city messages instead of inventing a second owner. */
static void ShowHelp(void *userData, int32_t id, int32_t arg2, int32_t arg3)
{
    WindowsMenuState *const state = userData;
    (void)arg2; (void)arg3;
    if (state->messages == NULL) return;
    /* 0x004C5BF0 saves the window it is called from as the dialog's return
       window.  The dropdown has already restored the city window in the cell
       the city frame runs on (0x00D3B17C), so the host copy is refreshed from
       it first; otherwise the dialog would return to the menu window 3. */
    state->host->currentWindowId = *state->currentWindow;
    CityMessageDialogShow(state->messages, id, 0);
    /* 0x004C5BF0 leaves window 5 in the live byte. Refresh the settings copy,
       the way the main-menu hook does, so SyncOut does not put the menu's
       own window back. */
    state->settings.currentWindow = state->host->currentWindowId;
    state->host->graphics.redrawRequested = 1;
}

/* 0x004023A0 clears its cells before it opens a window; the owners hold
   them, so the cleared values are written to each bound cell first. */
static void StoreCell(int32_t *cell, uint32_t value)
{
    if (cell != NULL) *cell = (int32_t)value;
}

static void FlushRestartCells(WindowsMenuState *state)
{
    const WindowsMenuRestartCells *const cells = &state->restartCells;
    const MenuRestartSlots *const slots = &state->menu.restart;
    StoreCell(cells->sweepCountdown, slots->sweepCountdown);
    StoreCell(cells->frogPlagueCountdown, slots->frogPlagueCountdown);
    StoreCell(cells->pyramidCountdown, slots->pyramidCountdown);
    StoreCell(cells->hailCountdown, slots->hailCountdown);
    StoreCell(cells->constructionTool, slots->constructionTool);
    StoreCell(cells->buildingToolPending, slots->buildingToolPending);
    StoreCell(cells->cityOverlay, slots->cityOverlay);
    StoreCell(cells->previousCityOverlay, slots->previousCityOverlay);
}

/* Restart opens the main menu through the dispatch hook. The hook changes the live
   window, so the settings window is refreshed to keep SyncOut from undoing it. */
static void ShowMainMenuHook(void *userData)
{
    WindowsMenuState *const state = userData;
    WindowsStartupHost *const host = state->host;
    FlushRestartCells(state);
    if (host->openMainMenu == NULL) return;
    host->openMainMenu(host->openMainMenuUser);
    state->settings.currentWindow = host->currentWindowId;
    /* 0x004CB6A0 raises the window redraw 0x00E38DCA; SyncOut keeps it. */
    state->settings.redrawRequested = 1;
}

/* Entry mode 1 (a campaign game): 0x00516BB0, then 0x00516990. */
static void OpenPlayerSelectionHook(void *userData)
{
    WindowsMenuState *const state = userData;
    const WindowsMenuRestartCells *const cells = &state->restartCells;
    FlushRestartCells(state);
    if (cells->openPlayerSelection == NULL) return;
    cells->openPlayerSelection(cells->frontEndUser);
    state->settings.currentWindow = state->host->currentWindowId;
    state->settings.redrawRequested = 1;
}

static void OpenSelectedPlayerMenuHook(void *userData)
{
    WindowsMenuState *const state = userData;
    const WindowsMenuRestartCells *const cells = &state->restartCells;
    if (cells->openSelectedPlayerMenu == NULL) return;
    cells->openSelectedPlayerMenu(cells->frontEndUser);
    state->settings.currentWindow = state->host->currentWindowId;
    state->settings.redrawRequested = 1;
}

/* 0x004D3C40 over the loaded scene's records. */
static void ResetMissionRecordsHook(void *userData)
{
    WindowsMenuState *const state = userData;
    if (state->restartCells.missionRecords != NULL)
        MissionRecordsReset(state->restartCells.missionRecords);
}

#define SETTINGS_ACTION(name, owner) \
    static void name(void *userData) \
    { \
        WindowsMenuState *const state = userData; \
        const uint8_t before = *state->currentWindow; \
        SyncIn(state); \
        owner(&state->settings); \
        SyncOut(state); \
        ReportRow(state, #owner, before); \
    }

#define MENU_ACTION(name, owner) \
    static void name(void *userData) \
    { \
        WindowsMenuState *const state = userData; \
        const uint8_t before = *state->currentWindow; \
        SyncIn(state); \
        owner(&state->menu); \
        SyncOut(state); \
        ReportRow(state, #owner, before); \
    }

/* File row 0, 0x004023A0: the editor flag 0x00605A3C and the entry mode
   0x007027B4 are read from their live cells, and the cleared cells are
   written back to their owners. */
static void InvokeRestart(void *userData)
{
    WindowsMenuState *const state = userData;
    const WindowsMenuRestartCells *const cells = &state->restartCells;
    const uint8_t before = *state->currentWindow;
    SyncIn(state);
    state->menu.editorMode = cells->editorMode != NULL ?
        (uint32_t)*cells->editorMode : 0u;
    state->menu.entryMode = cells->entryMode != NULL ? *cells->entryMode : 0u;
    MenuRestart(&state->menu);
    FlushRestartCells(state);
    SyncOut(state);
    ReportRow(state, "MenuRestart", before);
}
MENU_ACTION(invokeRequestEscape, MenuRequestEscape)
MENU_ACTION(invokeCycleTooltips, MenuCycleTooltips)
MENU_ACTION(invokeToggleWarnings, MenuToggleWarnings)
MENU_ACTION(invokeToggleAutosave, MenuToggleAutosave)
MENU_ACTION(invokeTogglePyramidSpeedup, MenuTogglePyramidSpeedup)
MENU_ACTION(invokeToggleClassicalNames, MenuToggleClassicalNames)
MENU_ACTION(invokeHelp, MenuHelp)
MENU_ACTION(invokeAbout, MenuAbout)
SETTINGS_ACTION(invokeDisplayOpen, SettingsDisplayOpen)
SETTINGS_ACTION(invokeSoundOpen, SettingsSoundOpen)
SETTINGS_ACTION(invokeSpeedOpen, SettingsSpeedOpen)
SETTINGS_ACTION(invokeOptionsOpen, SettingsOptionsOpen)
SETTINGS_ACTION(invokeDifficultyOpen, SettingsDifficultyOpen)

/* Row owners per header, in native row order. Every row now has an owner. */
typedef void (*MenuRowInvoke)(void *userData);

/* 402450/402540/402630 enter the saved-game dialog in load, save or delete
   mode. The owner that holds the native file list runs them; see
   WindowsStartupDispatchOpenFileDialog. */
enum { FileDialogModeSave = 0, FileDialogModeLoad = 1,
       FileDialogModeDelete = 2,
       /* The editor's map dialog: Load map 0x00409580, Save map 0x00409830
          (FileDialogOpenMode of the startup dispatch). */
       FileDialogModeMapLoad = 3, FileDialogModeMapSave = 4 };
static void OpenFileDialog(void *userData, int32_t mode)
{
    WindowsMenuState *const state = userData;
    const uint8_t before = *state->currentWindow;
    if (state->openFileDialog == NULL) return;
    state->openFileDialog(state->openFileDialogUser, mode);
    ReportRow(state, mode == FileDialogModeLoad ? "402450 load" :
        mode == FileDialogModeDelete ? "402630 delete" :
        mode == FileDialogModeMapLoad ? "409580 load map" :
        mode == FileDialogModeMapSave ? "409830 save map" : "402540 save",
        before);
}
static void InvokeMapLoad(void *userData)
{ OpenFileDialog(userData, FileDialogModeMapLoad); }
static void InvokeMapSave(void *userData)
{ OpenFileDialog(userData, FileDialogModeMapSave); }
static void InvokeEnterLoad(void *userData)
{ OpenFileDialog(userData, FileDialogModeLoad); }
static void InvokeEnterSave(void *userData)
{ OpenFileDialog(userData, FileDialogModeSave); }
static void InvokeEnterDelete(void *userData)
{ OpenFileDialog(userData, FileDialogModeDelete); }

/* File row 2: 0x00418510 runs on the campaign and scene state the startup
   dispatch owns; see WindowsStartupDispatchMissionReplay. */
static void InvokeMissionReplay(void *userData)
{
    WindowsMenuState *const state = userData;
    const uint8_t before = *state->currentWindow;
    if (state->missionReplay == NULL) return;
    state->missionReplay(state->missionReplayUser);
    ReportRow(state, "418510 replay", before);
}

static const MenuRowInvoke fileInvokes[6] = {
    InvokeRestart,          /* 4023A0 restart */
    InvokeMissionReplay,   /* 418510 campaign continue */
    InvokeEnterLoad,       /* 402450 */
    InvokeEnterSave,       /* 402540 */
    InvokeEnterDelete,     /* 402630 */
    invokeRequestEscape,   /* 402B90 */
};
static const MenuRowInvoke optionsInvokes[8] = {
    invokeDisplayOpen,     /* 402BC0 */
    invokeSoundOpen,       /* 402EE0 */
    invokeSpeedOpen,       /* 4032C0 */
    invokeOptionsOpen,     /* 402BE0 */
    invokeToggleClassicalNames, /* 40C7D0 */
    invokeDifficultyOpen,  /* 402E30 */
    invokeToggleAutosave,  /* 403500 */
    invokeTogglePyramidSpeedup, /* 403540 */
};
static const MenuRowInvoke helpInvokes[4] = {
    invokeHelp,             /* 4033F0 help */
    invokeCycleTooltips,   /* 403410 */
    invokeToggleWarnings,  /* 403490 */
    invokeAbout,            /* 403400 about */
};
/* 40A0E0 for every Overseers row; the row parameter is in D3B198. */
static void InvokeAdvisor(void *userData)
{
    WindowsMenuState *const state = userData;
    const uint8_t before = *state->currentWindow;
    if (state->openAdvisor != NULL) state->openAdvisor(state->openAdvisorUser);
    ReportRow(state, "40A0E0 advisor", before);
}
static const MenuRowInvoke overseersInvokes[13] = {
    InvokeAdvisor, InvokeAdvisor, InvokeAdvisor, InvokeAdvisor, InvokeAdvisor,
    InvokeAdvisor, InvokeAdvisor, InvokeAdvisor, InvokeAdvisor, InvokeAdvisor,
    InvokeAdvisor, InvokeAdvisor, InvokeAdvisor,
};

int32_t WindowsMenuStateInvokeOption(WindowsMenuState *state,
    uint32_t token, uint32_t parameter, uint32_t editorMode)
{
    const uint8_t before = *state->currentWindow;
    SyncIn(state);
    /* 0x00425C40 and 0x004261D0 publish the record's parameter in 0x00D3B198
       before the callback; the owners read it from the synced state. */
    state->host->buttonParameter = (int32_t)parameter;
    state->settings.buttonParameter = parameter;
    switch (token) {
    case ActionSettingsFullscreen: SettingsPostFullscreen(&state->settings); break;
    case ActionSettingsDisplayMode:
        SettingsPostDisplayMode(&state->settings); break;
    case ActionSettingsOptionToggle: SettingsOptionToggle(&state->settings); break;
    case ActionSettingsReturnToCity: SettingsReturnToCity(&state->settings); break;
    case ActionSettingsSoundToggle: SettingsSoundToggle(&state->settings); break;
    case ActionSettingsSoundCancel: SettingsSoundCancel(&state->settings); break;
    case ActionSettingsSpeedCancel: SettingsSpeedCancel(&state->settings); break;
    case ActionSettingsMusicVolume:
        SettingsMusicVolumeAdjust(&state->settings); break;
    case ActionSettingsSpeechVolume:
        SettingsSpeechVolumeAdjust(&state->settings); break;
    case ActionSettingsEffectsVolume:
        SettingsEffectsVolumeAdjust(&state->settings); break;
    case ActionSettingsCityVolume:
        SettingsCityVolumeAdjust(&state->settings); break;
    case ActionSettingsScrollSpeed:
        SettingsScrollSpeedAdjust(&state->settings); break;
    case ActionSettingsGameSpeed:
        /* 0x00403320 takes the live cells, not the settings action state. */
        SettingsChangeGameSpeed(parameter, editorMode,
            &state->settings.settings->gameSpeed,
            &state->settings.redrawRequested);
        break;
    default: {
        char line[120];
        (void)snprintf(line, sizeof(line),
            "LostTomb: option control 0x%08lx has no bound owner\n",
            (unsigned long)token);
        WindowsDiagnosticLog(line);
        SyncOut(state);
        return 0;
    }
    }
    SyncOut(state);
    {
        char owner[24];
        (void)snprintf(owner, sizeof(owner), "0x%08lx", (unsigned long)token);
        ReportRow(state, owner, before);
    }
    return 1;
}

void WindowsMenuStateInitialize(WindowsMenuState *state,
    WindowsStartupHost *host, const WindowsMenuLabels *labels)
{
    memset(state, 0, sizeof(*state));
    state->host = host;
    state->settings.settings = &host->settings;
    state->settings.defaults = &state->defaults;
    state->settings.sound = &host->sound.state;
    state->settings.soundOperations = &host->sound.streamOperations;
    state->settings.platformContext = host;
    state->settings.postMessage = PostHostMessage;
    /* Native 0x0060579C..C3 is populated from the live settings before the
       first options dialog.  Keep cancel actions lossless on the first open. */
    state->defaults.scrollSpeed = host->settings.scrollSpeed;
    state->defaults.gameSpeed = host->settings.gameSpeed;
    state->defaults.cityVolume = host->settings.soundCityVolume;
    state->defaults.cityEnabled = host->settings.soundCityEnabled;
    state->defaults.effectsVolume = host->settings.soundEffectsVolume;
    state->defaults.effectsEnabled = host->settings.soundEffectsEnabled;
    state->defaults.speechVolume = host->settings.soundSpeechVolume;
    state->defaults.speechEnabled = host->settings.soundSpeechEnabled;
    state->defaults.musicVolume = host->settings.soundMusicVolume;
    state->defaults.musicEnabled = host->settings.soundMusicEnabled;
    state->menu.ui = &state->settings;
    state->menu.tooltipsLabelPrimary = labels->tooltipsPrimary;
    state->menu.tooltipsLabelSecondary = &state->tooltipsSecondaryStorage;
    state->menu.warningsLabel = labels->warnings;
    state->menu.autosaveLabel = labels->autosave;
    state->menu.pyramidLabel = labels->pyramidSpeedup;
    state->menu.classicalNamesLabel = labels->classicalNames;
    /* 0x004147F0 wrote the loaded settings into these row words (0x005C9022,
       0x005C9062, 0x005C9032, 0x005C8FF2, 0x005C9002, 0x005C8FD2) before the
       menu existed; the host kept them in menuIndexCells. A zero cell is a
       word the load left at its table default. */
    {
        uint16_t *const words[6] = {labels->tooltipsPrimary,
            &state->tooltipsSecondaryStorage, labels->warnings, labels->autosave,
            labels->pyramidSpeedup, labels->classicalNames};
        for (size_t i = 0; i < 6; ++i)
            if (words[i] != NULL && host->menuIndexCells[i] != 0)
                *words[i] = (uint16_t)host->menuIndexCells[i];
    }
    state->menu.openOperation = "open";
    state->menu.editorGuideFilename = "mission editor guide.txt";
    state->menu.userData = state;
    state->menu.showHelp = ShowHelp;
    state->menu.showMainMenuWindow = ShowMainMenuHook;
    state->menu.openPlayerSelection = OpenPlayerSelectionHook;
    state->menu.openSelectedPlayerMenu = OpenSelectedPlayerMenuHook;
    state->menu.resetMissionRecords = ResetMissionRecordsHook;
    state->menu.soundReady = (uint32_t)(host->sound.ready != 0);
}

void WindowsMenuStateBindFrame(WindowsMenuState *state,
    uint8_t *currentWindow, uint32_t *keepOpen)
{
    state->currentWindow = currentWindow;
    state->keepOpen = keepOpen;
}

void WindowsMenuStateBindMapPoints(WindowsMenuState *state,
    ScenarioMetadata *metadata)
{
    state->mapPoints = metadata;
}

void WindowsMenuStateBindMessages(WindowsMenuState *state,
    const CityMessageQueueContext *messages)
{
    state->messages = messages;
}

/* Editor File row 4, 0x00402BB0. */
static void InvokeEditorExit(void *userData)
{
    WindowsMenuState *const state = userData;
    const uint8_t before = *state->currentWindow;
    SyncIn(state);
    EditorMenuExit(&state->settings.currentWindow,
        &state->settings.redrawRequested);
    SyncOut(state);
    ReportRow(state, "EditorMenuExit", before);
}

/* 0x00403C00 for 0x00409540 over the editor's list cells; the size target
   is 0x00605A18. */
static void OpenSelectList(void *userData, int32_t x, int32_t y,
    int32_t count, int32_t group, int32_t textBase, uint8_t *target8,
    int16_t *target16, int32_t *target32, int32_t use, int32_t targetKind,
    uint8_t keepItems, void *onChoose, uint8_t inEditor, int32_t rows,
    int32_t heading)
{
    WindowsMenuState *const state = userData;
    const SelectionPopupRequest request = {x, y, count, group, textBase,
        target8, target16, target32, use, targetKind, keepItems,
        onChoose != NULL, inEditor, rows, heading};
    WindowsEditorSelectListOpen(&state->settings.currentWindow, &request);
}
static void InvokeNewMap(void *userData) /* 0x00409540 */
{
    WindowsMenuState *const state = userData;
    const uint8_t before = *state->currentWindow;
    SyncIn(state);
    state->menu.newMapSize = &WindowsEditorSelectList()->newMapSize;
    state->menu.openSelectList = OpenSelectList;
    MenuNewMapOpen(&state->menu);
    SyncOut(state);
    ReportRow(state, "MenuNewMapOpen", before);
}

static int32_t GuideShowWindow(void *userData, uintptr_t window,
    int32_t command)
{
    (void)userData;
    return ShowWindow((HWND)window, command);
}
static uintptr_t GuideShellExecute(void *userData, uintptr_t window,
    const char *operation, const char *filename, const char *parameters,
    const char *directory, int32_t show)
{
    (void)userData;
    return (uintptr_t)ShellExecuteA((HWND)window, operation, filename,
        parameters, directory, show);
}
static void InvokeEditorGuide(void *userData) /* 0x004034D0 */
{
    WindowsMenuState *const state = userData;
    const uint8_t before = *state->currentWindow;
    SyncIn(state);
    state->menu.showWindow = GuideShowWindow;
    state->menu.shellExecute = GuideShellExecute;
    MenuOpenEditorGuide(&state->menu);
    SyncOut(state);
    ReportRow(state, "MenuOpenEditorGuide", before);
}

/* The Resets menu, native rows 0x005C9190: each clears one kind of map point
   to -1, and the last refreshes the map. */
static void InvokeResetPredatorPoints(void *userData) /* 0x004060E0 */
{
    ScenarioMetadata *const m = ((WindowsMenuState *)userData)->mapPoints;
    if (m != NULL) DropdownResetTwoDwordPairs(
        (uint32_t *)(void *)m->shortEntryX, (uint32_t *)(void *)m->shortEntryY);
}
static void InvokeResetFishingPoints(void *userData) /* 0x00406100 */
{
    ScenarioMetadata *const m = ((WindowsMenuState *)userData)->mapPoints;
    if (m != NULL) DropdownResetFourPairs(
        (uint32_t *)(void *)m->fishingPointX, (uint32_t *)(void *)m->fishingPointY);
}
static void InvokeResetInvasionPoints(void *userData) /* 0x00406170 */
{
    ScenarioMetadata *const m = ((WindowsMenuState *)userData)->mapPoints;
    if (m != NULL) DropdownResetSixteenWordPairs(
        (uint16_t *)(void *)m->invasionPointX, (uint16_t *)(void *)m->invasionPointY);
}
static void InvokeResetLandingPoints(void *userData) /* 0x00406140 */
{
    ScenarioMetadata *const m = ((WindowsMenuState *)userData)->mapPoints;
    if (m != NULL) DropdownResetThreePairs(
        (uint32_t *)(void *)m->seaLandingX, (uint32_t *)(void *)m->seaLandingY);
}
static void InvokeResetPreyPoints(void *userData) /* 0x00406070 */
{
    ScenarioMetadata *const m = ((WindowsMenuState *)userData)->mapPoints;
    if (m != NULL) DropdownResetFourDwordPairs(
        (uint32_t *)(void *)m->wideEntryX, (uint32_t *)(void *)m->wideEntryY);
}
static void InvokeRefreshMap(void *userData) /* 0x00406090 */
{
    WindowsCityKeysRefreshEditor(((WindowsMenuState *)userData)->host);
}

static const MenuRowInvoke editorFileInvokes[4] = {
    InvokeNewMap,          /* 409540 */
    InvokeMapLoad,         /* 409580 map file dialog */
    InvokeMapSave,         /* 409830 validate and save */
    InvokeEditorExit,      /* 402BB0 */
};
static const MenuRowInvoke editorOptionsInvokes[4] = {
    invokeDisplayOpen, invokeSoundOpen, invokeSpeedOpen, invokeOptionsOpen,
};
static const MenuRowInvoke editorHelpInvokes[3] = {
    invokeHelp, invokeCycleTooltips,
    InvokeEditorGuide,     /* 4034D0 */
};
static const MenuRowInvoke editorResetsInvokes[6] = {
    InvokeResetPredatorPoints, InvokeResetFishingPoints,
    InvokeResetInvasionPoints, InvokeResetLandingPoints,
    InvokeResetPreyPoints, InvokeRefreshMap,
};

int32_t WindowsMenuStateFillEditorRowActions(
    WindowsMenuState *state, int32_t header,
    MenuDropdownAction *actions, int32_t count)
{
    const MenuRowInvoke *invokes = NULL;
    int32_t expected = 0;
    switch (header) {
    case 0: invokes = editorFileInvokes; expected = 4; break;
    case 1: invokes = editorOptionsInvokes; expected = 4; break;
    case 2: invokes = editorHelpInvokes; expected = 3; break;
    case 3: invokes = editorResetsInvokes; expected = 6; break;
    default: return 0;
    }
    if (count != expected) return 0;
    for (int32_t i = 0; i < count; ++i) {
        actions[i].invoke = invokes[i];
        actions[i].userData = state;
    }
    return 1;
}

int32_t WindowsMenuStateFillRowActions(
    WindowsMenuState *state, int32_t header,
    MenuDropdownAction *actions, int32_t count)
{
    const MenuRowInvoke *invokes = NULL;
    int32_t expected = 0;
    switch (header) {
    case 0: invokes = fileInvokes; expected = 6; break;
    case 1: invokes = optionsInvokes; expected = 8; break;
    case 2: invokes = helpInvokes; expected = 4; break;
    case 3: invokes = overseersInvokes; expected = 13; break;
    default: return 0;
    }
    if (count != expected) return 0;
    /* Rows without an owner are logged once per header (the dropdown skips them). */
    char unbound[160] = "";
    int32_t missing = 0;
    for (int32_t i = 0; i < count; ++i) {
        actions[i].invoke = invokes[i];
        actions[i].userData = state;
        if (invokes[i] == NULL) {
            char item[24];
            (void)snprintf(item, sizeof(item), " %d", (int)(i + 1));
            const size_t used = strlen(unbound);
            if (used + strlen(item) < sizeof(unbound))
                (void)snprintf(unbound + used, sizeof(unbound) - used, "%s", item);
            ++missing;
        }
    }
    static int32_t reported[4] = {0, 0, 0, 0};
    if (missing != 0 && header >= 0 && header < 4 && reported[header] == 0) {
        char line[220];
        reported[header] = 1;
        (void)snprintf(line, sizeof(line),
            "LostTomb: menu header %d rows without an owner:%s (see NEXT.md)\n",
            (int)header, unbound);
        WindowsDiagnosticLog(line);
    }
    return 1;
}
