#include "platform/WindowsStartupDispatch.h"
#include "ui/MenuModeIds.h"
#include "platform/WindowsClock.h"
#include "ui/WindowIds.h"
#include "platform/WindowsAdvisors.h"
#include "ui/CampaignMenu.h"
#include "ui/FrontMenuAction.h"
#include "ui/MainMenu.h"
#include "ui/MapSelectionInvasions.h"
#include "ui/LoadSaveDialog.h"
#include "scenario/CampaignContinue.h"
#include "scenario/SavedSceneNative.h"
#include "ui/PlayerSelection.h"
#include "platform/WindowsMissionRuntime.h"
#include "platform/WindowsCityKeys.h"
#include "platform/WindowsCityUi.h"
#include "platform/WindowsDisplayMode.h"
#include "platform/WindowsTimedWindow.h"
#include "platform/WindowsMenuState.h"
#include "runtime/FileExtensionOperations.h"
#include "runtime/FileExistsMediaFallback.h"
#include "scenario/MapFileExists.h"
#include "ui/FileDialogConfirm.h"
#include "scenario/LoadExtensions.h"
#include "scenario/CampaignStart.h"
#include "ui/MissionSpeechScreen.h"
#include "runtime/SoundStreamFade.h"
#include "runtime/FramePixelEffectLive.h"
#include "ui/SidebarBackground.h"
#include "assets/SpritePixelConversion.h"
#include "ui/MenuSystemActions.h"
#include "editor/MapDialogAction.h"
#include "editor/Validation.h"
#include "commerce/EmpireQueries.h"
#include "core/MemoryStrings.h"
#include "runtime/GameStateInitialization.h"

#include <windowsx.h>
#include <shellapi.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const MenuRect playerSelectionRects[16] = {
    {160,128,448,144}, {160,144,448,160}, {160,160,448,176},
    {160,176,448,192}, {160,192,448,208}, {160,208,448,224},
    {160,224,448,240}, {160,240,448,256}, {160,256,448,272},
    {160,272,448,288}, {160,288,448,304}, {160,304,448,320},
    {142,332,267,357}, {276,332,406,357}, {418,332,498,357},
    {196,362,446,387}
};
static const MenuRect savedGameRowRects[12] = {
    {160,128,448,144}, {160,144,448,160}, {160,160,448,176},
    {160,176,448,192}, {160,192,448,208}, {160,208,448,224},
    {160,224,448,240}, {160,240,448,256}, {160,256,448,272},
    {160,272,448,288}, {160,288,448,304}, {160,304,448,320}
};

enum {
    FamilyMessageNone = 0,
    FamilyMessageDelete = 1,
    FamilyMessageDuplicate = 2
};

static void LoadSelectedFamily(WindowsStartupDispatch *dispatch);
static void PlayerProfileActionsBind(
    WindowsStartupDispatch *dispatch,
    PlayerProfileActions *actions);

/* The profile save writes the campaign and the suffix after it as one block. */
_Static_assert(offsetof(WindowsStartupHost, campaignProfileSuffix) ==
        offsetof(WindowsStartupHost, campaign) + sizeof(Campaign),
    "campaign profile suffix follows the campaign");

static void *ProfileFileOpen(const char *path, const char *mode)
{
    FILE *file = NULL;
    if (fopen_s(&file, path, mode) != 0) return NULL;
    return file;
}

static uint32_t ProfileFileRead(CampaignProfileFile *profile,
                                  uint32_t size, uint32_t count, void *file)
{
    return (uint32_t)fread(profile, size, count, (FILE *)file);
}

static int32_t ProfileFileSeek(void *file, int32_t offset, int32_t origin)
{
    return fseek((FILE *)file, offset, origin);
}

static uint32_t ProfileFileWrite(const void *data, uint32_t size,
                                   uint32_t count, void *file)
{
    return (uint32_t)fwrite(data, size, count, (FILE *)file);
}

static int32_t ProfileFileClose(void *file)
{
    return fclose((FILE *)file);
}

static const CampaignProfileFileOps campaignProfileFiles = {
    "rb", "wb", ProfileFileOpen, ProfileFileRead, ProfileFileWrite,
    ProfileFileSeek, ProfileFileClose
};

static void MapSelectionAdjustDifficultyUi(
    WindowsStartupDispatch *dispatch, int32_t decrement)
{
    WindowsStartupHost *const host = dispatch->host;
    int32_t difficulty = host->settings.difficulty + (decrement ? -1 : 1);
    if (difficulty < 0) difficulty = 0;
    else if (difficulty > 4) difficulty = 4;
    host->settings.difficulty = difficulty;
    (void)BuildingModelLoad(&host->buildingModelContext);
    (void)FigureModelLoad(&host->figureModelContext);
    (void)TaxSentimentModelLoad(&host->taxModelContext);
    host->graphics.redrawRequested = 1;
}

static uint32_t FrameClock(void *userData)
{
    (void)userData;
    return WindowsTickCountMs();
}

static void PresentFrame(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    WindowsStartupHostPresentFrame(dispatch->host);
}

/* The hailstorm countdown 0x0078D7A0 that the refresh 0x004D0280 reads is
   the mission scene's cell; it keeps its last value without a mission. */
static void SyncHailstormCountdown(WindowsStartupDispatch *dispatch)
{
    const MissionScene *const scene = dispatch->missionRuntime != NULL ?
        WindowsMissionRuntimeScene(dispatch->missionRuntime) : NULL;
    const SavedSceneStorage *const saved =
        scene != NULL ? MissionSceneStorage(scene) : NULL;
    const int32_t *const countdown = saved != NULL ?
        SavedSceneNativeSymbol(saved,
            SceneNativeSoundCountdownThird, sizeof(int32_t)) : NULL;
    if (countdown != NULL) dispatch->refresh.hailstormCountdown = *countdown;
}

/* 0x0051E990 from the hailstorm refresh, after the game frame released the
   back buffer: the sidebar is drawn again under a lock of its own, through
   the game frame's drawing context. The city UI's drawing contexts hold the
   pixels of the frame's lock; a lock that returned other pixels would leave
   them stale, so it draws nothing. */
static void RefreshDrawSidebarBackground(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    WindowsStartupHost *const host = dispatch->host;
    ImageDrawContext *const imageDraw =
        dispatch->missionRuntime != NULL ?
        WindowsMissionRuntimeImageDraw(dispatch->missionRuntime) :
        NULL;
    const SidebarBackgroundState *sidebar;
    const SidebarBackgroundOperations *operations;
    uint8_t *pixels;
    int32_t pitchBytes;
    if (imageDraw == NULL ||
        WindowsCityUiSidebar(host, &sidebar, &operations) == 0 ||
        WindowsStartupHostBeginGameFrame(host, &pixels,
            &pitchBytes) == 0) {
        return;
    }
    if (pixels == imageDraw->surfacePixels &&
        pitchBytes == imageDraw->pitchBytes) {
        host->gameImageDraw = imageDraw;
        SidebarDrawBackground(sidebar, operations);
    }
    WindowsStartupHostEndGameFrame(host);
}

/* 0x004D0650 from the refresh's screen fade. The native writes the back
   pixels that 0x004D0480 probed once; here each step locks the frame and
   runs the effect over the fade object with that lock as its back pixels,
   the lock's pitch as its row width, and, behind a 32-bit desktop surface,
   the host's 16-bit frame in the sprite pixel format. The fade keeps the
   step count the effect leaves. Width limit: the sidebar edge 0x00F53F64,
   or 0x00F53F60 while the sidebar 0x00F53F78 is collapsed. */
static void RefreshScreenFadeStep(void *userData, ScreenFade *fade,
    int32_t bufferIndex)
{
    WindowsStartupDispatch *const dispatch = userData;
    WindowsStartupHost *const host = dispatch->host;
    const RandomGeneratorContext *const random =
        WindowsStartupHostGameRandom(host);
    const SidebarBackgroundState *sidebar;
    const SidebarBackgroundOperations *operations;
    uint8_t *pixels;
    int32_t pitchBytes;
    if (bufferIndex != ScreenFadeBackPixels || random == NULL ||
        WindowsCityUiSidebar(host, &sidebar, &operations) == 0 ||
        WindowsStartupHostBeginGameFrame(host, &pixels,
            &pitchBytes) == 0) {
        return;
    }
    {
        const FramePixelEffectContext context = {random,
            sidebar->collapsedX, sidebar->sidebarX, sidebar->collapsed};
        ScreenFade frame = *fade;
        frame.pixels[ScreenFadeBackPixels] =
            (uint16_t *)(void *)pixels;
        frame.width = pitchBytes / (int32_t)sizeof(uint16_t);
        frame.height = host->graphics.renderHeight;
        if (host->gameFrameDestinationBits != 16) {
            frame.pixelFormat = host->spritePixels.pixelMode ==
                SpritePixelModeRgb565 ?
                ScreenFadeFormatRgb565 :
                ScreenFadeFormatRgb555;
        }
        FramePixelEffectLive(&frame, &context,
            ScreenFadeBackPixels);
        fade->steps = frame.steps;
    }
    WindowsStartupHostEndGameFrame(host);
}

static void ClearVideoBuffer(void *userData)
{
    WindowsStartupHost *const host = userData;
    (void)GraphicsSurfacesClear(&host->graphics,
        &host->graphicsOperations);
}

static void WindowVideoClear(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    ClearVideoBuffer(dispatch->host);
}

/* 0x00538DC0 from an in-game owner (the victory videos of 0x004EA2C0):
   the window it selects (the video, or the return window when the movie
   cannot open) reaches the host copy the mission frame hands back. */
/* 0x004D8D8D/0x004D8DCE: windows 0x13 and 0x4A give their input to the
   message dialog controls while its video flag is set. */
static void VideoDialogInput(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    if (WindowsMissionRuntimeMessageVideoInput(dispatch->missionRuntime,
            dispatch->input.mouseX, dispatch->input.mouseY) != 0)
        dispatch->refresh.currentWindowId = dispatch->host->currentWindowId;
}

static int32_t WindowVideoStart(void *userData, const char *path,
    int32_t x, int32_t y, int32_t flags, int32_t returnWindow)
{
    WindowsStartupDispatch *const dispatch = userData;
    const int32_t started = SmackerWindowVideoStart(&dispatch->video,
        path, x, y, flags, returnWindow, &dispatch->movieOpen);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
    return started;
}

static int32_t MapSelectionLoadCustomPreview(void *userData,
    const char *path, int32_t mode)
{
    WindowsStartupDispatch *const dispatch = userData;
    int32_t result;
    (void)mode;
    result = ScenarioPreviewLoadMap(
        &dispatch->customMapSelection.preview, path);
    if (result == 0) {
        dispatch->customMapSelection.previewInvasionCount =
            MapSelectionCountInvasions(
                (MapSelectionEventList *)(void *)
                    dispatch->customMapSelection.preview.events,
                &dispatch->customMapSelection.previewCurrentEvent,
                &dispatch->customMapSelection.previewInvasionSearch);
    }
    return result;
}

static int32_t MapSelectionLoadCampaignPreview(void *userData,
    int32_t packageIndex, int32_t skipInitialize)
{
    WindowsStartupDispatch *const dispatch = userData;
    int32_t result;
    (void)skipInitialize;
    if (packageIndex != 0) return 0;
    /* 0x0041F721: the row's mission stays in the settings byte 0x00E38EA8,
       which the start 0x0041F5C0 and the briefing load read. */
    dispatch->host->settings.missionId =
        dispatch->customMapSelection.warningTextId;
    result = ScenarioPreviewLoadCampaignMission(
        &dispatch->customMapSelection.preview, "mission1.pak",
        dispatch->customMapSelection.warningTextId);
    if (result != 0) {
        dispatch->customMapSelection.previewInvasionCount =
            MapSelectionCountInvasions(
                (MapSelectionEventList *)(void *)
                    dispatch->customMapSelection.preview.events,
                &dispatch->customMapSelection.previewCurrentEvent,
                &dispatch->customMapSelection.previewInvasionSearch);
    }
    return result;
}

static void MapSelectionActivateRow(
    WindowsStartupDispatch *dispatch, int32_t visibleRow)
{
    const MapSelectionOperations operations = {
        dispatch,
        MapSelectionLoadCustomPreview,
        MapSelectionLoadCampaignPreview,
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
    };
    MapSelectionActivate(&dispatch->customMapSelection,
        visibleRow, &operations,
        &dispatch->host->graphics.redrawRequested);
}

/* Native 0x00516BB0, through its C translation. */
static void FrontMenuOpenPlayerSelection(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    PlayerProfileActions actions;

    PlayerProfileActionsBind(dispatch, &actions);
    PlayerProfileOpenSelection(&actions);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

static int32_t FrontMenuShowWindow(void *userData, void *window,
                                      int32_t command)
{
    (void)userData;
    return ShowWindow((HWND)window, command);
}

static uintptr_t FrontMenuShellExecute(void *userData, void *window,
    const char *operation, const char *filename, const char *parameters,
    const char *directory, int32_t show)
{
    (void)userData;
    return (uintptr_t)ShellExecuteA((HWND)window, operation, filename,
        parameters, directory, show);
}

/* Native 0x0041F870 for every caller (the front menu 0x00417FF0, the main
   menu 0x004CB860, 0x00418640): the caller has set the mode 0x00704DB0. */
static void HostMapSelectionShow(WindowsStartupDispatch *dispatch)
{
    CustomMapSelectionState *const state =
        &dispatch->customMapSelection;
    const MapSelectionOperations operations = {
        dispatch,
        MapSelectionLoadCustomPreview,
        MapSelectionLoadCampaignPreview,
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
    };
    /* The host's list helpers keep the rows the native draw derives from
       the mode (13 campaign rows, 15 custom-map rows). */
    state->visibleRows =
        state->mapList == MapSelectionListCampaignMissions ? 13 : 15;
    MapSelectionShow(state, &dispatch->host->campaign,
        &operations, &dispatch->refresh.currentWindowId,
        &dispatch->host->graphics.redrawRequested,
        &dispatch->host->buttonParameter);
    dispatch->host->currentWindowId = WindowMapSelection;
    dispatch->mapSelectionFocusedButton = 0;
    dispatch->mapSelectionHoveredRow = -1;
}

static void FrontMenuOpenCustomMaps(void *userData)
{
    HostMapSelectionShow(userData);
}

static void FrontMenuOpenHighScores(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    (void)HighScoresLoad(&dispatch->highScores,
        &dispatch->highScoresOperations, "save\\highscore.jas");
    dispatch->host->graphics.redrawRequested = 1;
}

static int32_t FrontMenuPostMessage(void *userData, void *window,
    uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    (void)userData;
    return PostMessageA((HWND)window, message, (WPARAM)wparam,
        (LPARAM)lparam);
}

static void ExitBoxStopVideo(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    if (dispatch->transition.video->playbackActive != 0) {
        SmackerWindowVideoStop(dispatch->transition.video,
            &dispatch->movieStop);
    }
}

static const char *ExitBoxSelectText(void *userData, int32_t group,
    int32_t entry)
{
    WindowsStartupDispatch *const dispatch = userData;
    TextSelect(&dispatch->host->textSelection, group, entry);
    return dispatch->host->textSelection.current;
}

static int32_t ExitBoxHasMessage(void *userData)
{
    MSG message;
    (void)userData;
    return PeekMessageA(&message, NULL, 0, 0, PM_NOREMOVE) != 0;
}

static int32_t ExitBoxGetDispatchMessage(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    MSG message;
    const int messageResult = GetMessageA(&message, NULL, 0, 0);
    if (messageResult <= 0) {
        /* The nested confirmation loop consumed WM_QUIT.  Hand it back to
           WinMain's loop; otherwise the destroyed window leaves audio alive. */
        if (messageResult == 0) {
            PostQuitMessage((int)message.wParam);
        }
        dispatch->host->shutdownRequested = 1;
        return 0;
    }
    (void)TranslateMessage(&message);
    (void)DispatchMessageA(&message);
    return 1;
}

static void ExitBoxWaitMessage(void *userData)
{
    (void)userData;
    (void)WaitMessage();
}

/* Diagnostic-only: the scripted mouse is advanced by the game input update,
   which the nested modal loop of 0x00538CD0 never runs, so a scripted press
   could never reach the box's buttons. Take the same edges here that the
   dispatch frame takes from the native cells the script writes. Real input
   arrives as Win32 messages the modal loop dispatches, and is untouched. */
static void DiagnosticPumpModalInput(
    WindowsStartupDispatch *dispatch)
{
    const MouseUpdateState *mouse;
    if (WindowsGameInputDiagnosticMouseActive() == 0) return;
    if (WindowsGameInputUpdate(&dispatch->gameInput,
            dispatch->host) != MouseUpdateComplete) {
        return;
    }
    mouse = &dispatch->gameInput.mouse;
    dispatch->input.mouseX = mouse->logicalX;
    dispatch->input.mouseY = mouse->logicalY;
    if (mouse->leftButtonPressed != 0) {
        dispatch->leftPressActive = 1;
        dispatch->leftPressWindow = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 1;
    }
    if (mouse->leftButtonReleased != 0) {
        if (dispatch->leftPressActive != 0) {
            dispatch->input.mouseLeftWentUp = 1;
        }
        dispatch->leftPressActive = 0;
    }
}

static int32_t ExitBoxRunFrame(void *userData, const char *title,
    const char *body, uint32_t type)
{
    WindowsStartupDispatch *const dispatch = userData;
    MessageBoxState *const box = &dispatch->exitMessageBox;
    MenuRect buttonRects[MessageBoxMaxButtons];
    GenericButtonFocusState focusState = { 0 };
    int32_t index;

    DiagnosticPumpModalInput(dispatch);
    box->focusedButton = 0;
    (void)WindowsStartupHostDrawMessageBox(dispatch->host, box,
        title, body, type);
    for (index = 0; index < box->buttonCount; ++index) {
        buttonRects[index].left = box->buttons[index].left;
        buttonRects[index].top = box->buttons[index].top;
        buttonRects[index].right = box->buttons[index].right;
        buttonRects[index].bottom = box->buttons[index].bottom;
    }
    box->focusedButton = GenericRectsGetFocus(
        0, 0, buttonRects, box->buttonCount, dispatch->input.mouseX,
        dispatch->input.mouseY, &focusState);
    if (box->focusedButton != 0 &&
        dispatch->leftPressedThisFrame != 0 &&
        dispatch->leftPressWindow == 0x54) {
        MessageBoxSelect(box, box->focusedButton - 1);
    }
    dispatch->leftPressedThisFrame = 0;
    dispatch->input.mouseLeftWentUp = 0;
    dispatch->input.mouseRightWentUp = 0;
    (void)WindowsStartupHostDrawMessageBox(dispatch->host, box,
        title, body, type);
    WindowsStartupHostPresentFrame(dispatch->host);
    return box->activated != 0 ?
        box->buttons[box->selectedIndex].result : -1;
}

static void ExitBoxPostClose(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    (void)PostMessageA((HWND)dispatch->host->windowStartup.window.window,
        WM_CLOSE, 0, 0);
}

static int32_t FrontMenuShowExitBox(void *userData, const char *title,
    const char *body, uint32_t type)
{
    WindowsStartupDispatch *const dispatch = userData;
    MessageBoxState *const box = &dispatch->exitMessageBox;
    MessageBoxModalState state;
    const MessageBoxModalOperations operations = {
        dispatch, ExitBoxHasMessage, ExitBoxGetDispatchMessage,
        ExitBoxWaitMessage, ExitBoxRunFrame, ExitBoxPostClose
    };
    int32_t result;

    memset(box, 0, sizeof(*box));
    box->screenWidth = dispatch->host->graphics.renderWidth;
    box->screenHeight = dispatch->host->graphics.renderHeight;
    /* These variants are also the menu's measured/normal/large draw fonts. */
    box->titleFont = 640;
    box->bodyFont = 635;
    box->titleDrawFont = 641;
    state.box = box;
    state.currentWindowId = &dispatch->refresh.currentWindowId;
    state.redrawRequest = &dispatch->host->graphics.redrawRequested;
    state.postCloseRequested = &dispatch->exitPostCloseRequested;
    state.displayUnavailable = &dispatch->messageBoxDisplayUnavailable;
    state.displayReady = &dispatch->messageBoxDisplayReady;
    dispatch->exitMessageBoxActive = 1;
    dispatch->messageBoxDisplayUnavailable = 0;
    dispatch->messageBoxDisplayReady = 1;
    dispatch->host->currentWindowId = WindowModalMessageBox;
    result = MessageBoxShow(&state, &operations, title, body, type);
    dispatch->exitMessageBoxActive = 0;
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
    return result;
}

static void HostFrontMenuConfirmExit(WindowsStartupDispatch *dispatch)
{
    FrontMenuExitState state = {
        &dispatch->mouseButtonState,
        &dispatch->exitPostCloseRequested,
        &dispatch->host->graphics.redrawRequested
    };
    const FrontMenuExitOperations operations = {
        dispatch, ExitBoxStopVideo, ExitBoxSelectText,
        ExitBoxSelectText, FrontMenuShowExitBox
    };
    FrontMenuConfirmExit(&state, &operations);
    if (dispatch->exitPostCloseRequested != 0) {
        dispatch->exitPostCloseRequested = 0;
        (void)PostMessageA((HWND)dispatch->host->windowStartup.window.window,
            WM_CLOSE, 0, 0);
    }
    dispatch->leftPressActive = 0;
    dispatch->rightPressActive = 0;
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

static ReadOnlyFile *MainMenuOpenFile(void *userData,
    const char *filename, const char *mode)
{
    WindowsStartupDispatch *const dispatch = userData;
    (void)mode;
    return dispatch->host->files.operations->open(
        dispatch->host->files.userData, filename);
}

static int32_t MainMenuCloseFile(void *userData,
    ReadOnlyFile *file)
{
    WindowsStartupDispatch *const dispatch = userData;
    dispatch->host->files.operations->close(
        dispatch->host->files.userData, file);
    return 1;
}

static int32_t MainMenuCountMatchingFiles(void *userData,
    const char *pattern, int32_t searchMode)
{
    FileList files;
    int32_t count;
    (void)userData;
    FileListInitialize(&files);
    /* 0x004CB6A0 tests the list count (object +8), not the load result. */
    (void)FileListLoad(&files, pattern, (uint8_t)searchMode);
    count = files.count;
    FileListDestroy(&files);
    return count;
}

static void OpenSelectedPlayerMenu(
    WindowsStartupDispatch *dispatch)
{
    const MainMenuOpenOperations operations = {
        dispatch,
        MainMenuOpenFile,
        MainMenuCloseFile,
        MainMenuCountMatchingFiles
    };
    const MainMenuOpenContext context = {
        &dispatch->host->campaign.index,
        &dispatch->mainMenuWindow,
        dispatch->host->campaign.savedGamePath,
        dispatch->playerSelection.playerName,
        &operations
    };

    MainMenuWindowShow(&context);
    dispatch->refresh.currentWindowId =
        dispatch->mainMenuWindow.activeWindow;
    dispatch->host->currentWindowId =
        dispatch->mainMenuWindow.activeWindow;
}

static void ShowFamilyMessage(WindowsStartupDispatch *dispatch,
    int32_t firstTextEntry, uint8_t nativeButtonCount, uint8_t action)
{
    dispatch->familyMessagePreviousWindow =
        dispatch->refresh.currentWindowId;
    dispatch->familyMessageTextEntry = firstTextEntry;
    dispatch->familyMessageButtonCount = nativeButtonCount;
    dispatch->familyMessageAction = action;
    dispatch->familyMessageFocusedButton = 0;
    dispatch->familyMessagePreviousProfile =
        dispatch->playerSelection.selectedProfile;
    dispatch->refresh.currentWindowId = WindowPopup;
    dispatch->host->currentWindowId = WindowPopup;
    dispatch->host->graphics.redrawRequested = 1;
}

static void LoadSelectedFamily(WindowsStartupDispatch *dispatch)
{
    char directory[MAX_PATH];
    char profile[MAX_PATH];
    if (PlayerProfilePaths(
            dispatch->playerSelection.playerName,
            directory, sizeof(directory), profile, sizeof(profile)) != 0) {
        (void)CampaignProfileLoad(&dispatch->host->campaign,
            &campaignProfileFiles,
            dispatch->host->campaignProfileSuffix, profile);
    }
}

static void ReloadFamilyRegistry(WindowsStartupDispatch *dispatch,
    int32_t previousProfile)
{
    (void)PlayerSelectionLoadProfiles(
        &dispatch->playerSelection, previousProfile);
    if (dispatch->playerSelection.selectedProfile >= 0) {
        LoadSelectedFamily(dispatch);
    }
    dispatch->refresh.currentWindowId = WindowPlayerSelection;
    dispatch->host->currentWindowId = WindowPlayerSelection;
    dispatch->host->graphics.redrawRequested = 1;
    dispatch->playerSelectionFocusedButton = 0;
}

/* Native 0x00516C10: the new-family editor with text field 1 bound to the
   31-byte player-name buffer. */
static void BeginNewFamily(WindowsStartupDispatch *dispatch)
{
    TextInputState *const input = &dispatch->host->textInput;

    memset(dispatch->playerSelection.playerName, 0,
        PlayerNameCapacity);
    dispatch->refresh.currentWindowId = WindowNameInput;
    dispatch->host->currentWindowId = WindowNameInput;
    input->textBuffers[1] = dispatch->playerSelection.playerName;
    input->maxLengths[1] = 0x1f;
    *input->returnPressed = 0;
    TextInputActivate(input, 1);
    KeyboardHome(input);
    KeyboardEnd(input);
    dispatch->playerSelectionReturnWindow = WindowPlayerSelection;
    dispatch->host->graphics.redrawRequested = 1;
    dispatch->playerSelectionFocusedButton = 0;
}

static void ProfileLoadList(void *userData, const char *pattern)
{
    WindowsStartupDispatch *const dispatch = userData;
    PlayerSelectionLoadProfileList(&dispatch->playerSelection,
        pattern);
}

static void ProfileBeginNewFamily(void *userData)
{
    BeginNewFamily(userData);
}

static void ProfileOpenPopup(void *userData, int32_t message,
    PlayerPopupAccept accept, int32_t buttonCount)
{
    ShowFamilyMessage(userData, message, (uint8_t)buttonCount,
        accept == PlayerPopupAcceptBeginNewFamily ?
            FamilyMessageDuplicate : FamilyMessageNone);
}

static void ProfileShowMainMenu(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    OpenSelectedPlayerMenu(dispatch);
    dispatch->playerSelectionFocusedButton = 0;
}

static int32_t ProfileLoadCampaign(void *userData, const char *filename)
{
    WindowsStartupDispatch *const dispatch = userData;
    return CampaignLoad(&dispatch->host->campaign, filename,
        &dispatch->host->campaignFileOperations);
}

static int32_t ProfileLoadCampaignProfile(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    return CampaignProfileLoad(&dispatch->host->campaign,
        &campaignProfileFiles, dispatch->host->campaignProfileSuffix,
        path);
}

static int32_t ProfileSaveCampaignProfile(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    return CampaignProfileSave(&dispatch->host->campaign,
        &campaignProfileFiles, path);
}

static void *ProfileOpenFile(void *userData, const char *path,
    const char *mode)
{
    FILE *file = NULL;
    (void)userData;
    return fopen_s(&file, path, mode) == 0 ? file : NULL;
}

static int32_t ProfileCloseFile(void *userData, void *file)
{
    (void)userData;
    return fclose(file);
}

static int32_t ProfileCreateDirectory(void *userData, const char *path,
    void *security)
{
    (void)userData;
    return CreateDirectoryA(path, security) != 0;
}

static void PlayerProfileActionsBind(
    WindowsStartupDispatch *dispatch,
    PlayerProfileActions *actions)
{
    static const char profilePattern[] = "Save\\*.dat";
    PlayerSelectionState *const selection =
        &dispatch->playerSelection;

    actions->playerName = selection->playerName;
    actions->profiles = selection->profiles;
    actions->firstVisibleProfile = &selection->firstVisibleProfile;
    actions->selectedProfile = &selection->selectedProfile;
    actions->clickedRow = &dispatch->playerClickedRow;
    actions->currentWindowId = &dispatch->refresh.currentWindowId;
    actions->noticeCountdown = (uint8_t *)&dispatch->uiFeedbackCountdown;
    actions->redraw = &dispatch->host->graphics.redrawRequested;
    actions->profilePattern = profilePattern;
    actions->recordPath = dispatch->playerRecordPath;
    actions->directoryPath = dispatch->playerDirectoryPath;
    actions->userData = dispatch;
    actions->loadProfiles = ProfileLoadList;
    actions->beginNewFamily = ProfileBeginNewFamily;
    actions->openPopup = ProfileOpenPopup;
    actions->showMainMenu = ProfileShowMainMenu;
    actions->loadCampaign = ProfileLoadCampaign;
    actions->loadCampaignProfile = ProfileLoadCampaignProfile;
    actions->saveCampaignProfile = ProfileSaveCampaignProfile;
    actions->openFile = ProfileOpenFile;
    actions->closeFile = ProfileCloseFile;
    actions->createDirectory = ProfileCreateDirectory;
}

/* Native 0x00516C80, through its C translation. */
static void AcceptNewFamily(WindowsStartupDispatch *dispatch)
{
    PlayerProfileActions actions;

    PlayerProfileActionsBind(dispatch, &actions);
    PlayerProfileAcceptNew(&actions);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

static int32_t FamilyDeleteFile(void *userData, const char *path)
{
    (void)userData;
    return DeleteFileA(path) != 0;
}

static int32_t FamilyRemoveDirectory(void *userData, const char *path)
{
    (void)userData;
    return RemoveDirectoryA(path) != 0;
}

static void FamilyReloadAfterDelete(void *userData,
    int32_t previous)
{
    WindowsStartupDispatch *const dispatch = userData;
    ReloadFamilyRegistry(dispatch, previous);
    if (dispatch->playerSelection.profiles->count == 0)
        BeginNewFamily(dispatch);
}

static void DeleteSelectedFamily(WindowsStartupDispatch *dispatch)
{
    const PlayerDeleteOperations operations = {
        dispatch, FamilyDeleteFile, FamilyRemoveDirectory,
        FamilyReloadAfterDelete
    };
    PlayerSelectionConfirmDelete(&dispatch->playerSelection,
        1, &operations);
}

static void MainMenuStopSound(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    DigitalSoundStreamClose(&dispatch->host->sound.state, 0,
        &dispatch->host->sound.streamOperations);
}

static int32_t MainMenuHasCampaignHistory(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    return CampaignAnyMissionPlayed(
        &dispatch->host->campaign.index);
}

static int32_t MainMenuConfirmCampaignRestart(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    const char *const title = ExitBoxSelectText(dispatch, 5, 141);
    const char *const body = ExitBoxSelectText(dispatch, 5, 142);
    return FrontMenuShowExitBox(dispatch, title, body, 4);
}

static void MainMenuOpenMapSelection(void *userData)
{
    HostMapSelectionShow(userData);
}

static void HostMapSelectionBack(WindowsStartupDispatch *dispatch)
{
    const MapSelectionBackOperations operations = {
        dispatch, OpenSelectedPlayerMenu
    };
    MapSelectionBack(*dispatch->menuSelectionFlag605a3c,
        &dispatch->refresh.currentWindowId,
        &dispatch->host->graphics.redrawRequested, &operations);
    dispatch->host->currentWindowId =
        dispatch->refresh.currentWindowId;
}

static int32_t CampaignMenuPlayVideo(void *player, const char *path,
                                        int32_t x, int32_t y)
{
    WindowsStartupDispatch *const dispatch = player;
    WindowsStartupHost *const host = dispatch->host;
    int32_t played;

    host->currentWindowId = dispatch->refresh.currentWindowId;
    played = WindowsStartupHostPlayMovie(host, path, x, y);
    dispatch->refresh.currentWindowId = host->currentWindowId;
    return played;
}

static void CampaignMenuStartCampaign(void *userData, uint32_t period)
{
    WindowsStartupDispatch *const dispatch = userData;
    CampaignStartContext context =
        dispatch->host->settingsContext.campaign;
    context.settings = &dispatch->host->settings;
    /* 0x00417DD0 takes the period as a signed byte. */
    SettingsStartCampaign(&context, (int8_t)period);
}

static void CampaignMenuBeginBriefing(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    const TimedWindowTransitionStartContext transition = {
        &dispatch->timedTransition,
        WindowsTimedWindowValue(),
        &dispatch->timedTransitionNextWindow
    };
    const CampaignBriefingContext context = {
        &dispatch->host->campaignIndex,
        &dispatch->host->settings,
        (uint32_t)dispatch->host->settings.isCustomScenario,
        transition,
        &dispatch->briefing
    };
    /* File row 2 reaches this from inside the mission frame, whose city UI
       still holds the scene. Release the runtime at the next frame instead. */
    dispatch->missionRuntimeReleasePending = 1;
    CampaignBeginBriefing(&context);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

/* 0x007027B4: the loaded scene's cell while a mission scene exists, else
   the host's copy that the next scene starts from. */
static uint8_t *GameIsReplayCell(WindowsStartupDispatch *dispatch)
{
    uint8_t *const sceneReplay =
        WindowsMissionRuntimeReplayCell(dispatch->missionRuntime);
    return sceneReplay != NULL ? sceneReplay : &dispatch->host->gameIsReplay;
}

/* ---- Map selection start 0x0041F5C0 ---------------------------------- */
static void MapSelectionCloseSound(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    /* 0x0041F5CD: stream close 0x0055F561 of channel 0. */
    DigitalSoundStreamClose(&dispatch->host->sound.state, 0u,
        &dispatch->host->sound.streamOperations);
}

static void MapSelectionPrepareStart(void *userData, int32_t value)
{
    /* 0x0051F780 is a bare return. */
    (void)userData;
    (void)value;
}

static void MapSelectionLoadSelected(void *userData, const char *name,
    int32_t campaignKind)
{
    WindowsStartupDispatch *const dispatch = userData;
    WindowsStartupHost *const host = dispatch->host;
    (void)strncpy_s(host->scenarioName, sizeof host->scenarioName, name,
        _TRUNCATE);
    /* A campaign row loads again in the briefing's first frame 0x0041A180,
       which runs in the scene the briefing creates. */
    if (campaignKind != 0) return;
    if (dispatch->missionRuntime == NULL) {
        dispatch->missionRuntime = WindowsMissionRuntimeCreate(
            host, &dispatch->briefing, &dispatch->refresh.currentWindowId);
    }
    if (dispatch->missionRuntime == NULL) {
        WindowsDiagnosticLog(
            "LostTomb: custom map start has no mission scene\n");
        return;
    }
    WindowsMissionRuntimeStartCustomMap(dispatch->missionRuntime,
        name, campaignKind);
}

static void HostMapSelectionStart(WindowsStartupDispatch *dispatch)
{
    uint8_t transitionMode = 0;
    const MapSelectionOperations operations = {
        dispatch, MapSelectionLoadCustomPreview,
        MapSelectionLoadCampaignPreview, MapSelectionCloseSound,
        MapSelectionPrepareStart, MapSelectionLoadSelected,
        CampaignMenuBeginBriefing, NULL, NULL, NULL, NULL, NULL
    };
    const MapSelectionStartState state = {
        GameIsReplayCell(dispatch),
        &dispatch->refresh.currentWindowId, &transitionMode,
        &dispatch->host->graphics.redrawRequested
    };
    MapSelectionStart(&dispatch->customMapSelection, &operations,
        &state);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

static CampaignMenuState HostCampaignMenuState(
    WindowsStartupDispatch *dispatch)
{
    CampaignMenuState state = {
        &dispatch->refresh.currentWindowId,
        &dispatch->host->graphics.redrawRequested,
        &dispatch->menuField7027ac,
        &dispatch->menuField7027b0,
        &dispatch->menuCampaignMode6fdc98,
        (uint32_t *)(void *)&dispatch->customMapSelection.mapList,
        dispatch->menuSelectionFlag605a3c,
        &dispatch->menuSelectionFlag6de515,
        &dispatch->menuMapMode704dac,
        &dispatch->campaignStarted,
        &dispatch->host->settings.missionId,
        GameIsReplayCell(dispatch),
        (uint32_t *)(void *)&dispatch->host->settings.isCustomScenario,
        &dispatch->host->settings.cpu,
        &dispatch->host->graphics.screenWidth,
        &dispatch->host->graphics.screenHeight,
        &dispatch->campaignIntroPlayer,
        campaignPeriodMovies
    };
    dispatch->campaignIntroPlayer = dispatch;
    return state;
}

static void MainMenuOpenSavedGameDialog(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    /* The main-menu row 0x004CB910 calls the same dialog entry the File rows
       use, 0x00402450, which carries ebx = 1: load mode in 0x00D3B1C0 and
       return window 1 in 0x00D3B1BC. The caller then overwrites the return
       window with 0x30, so only the mode is set here. */
    dispatch->savedGameFirstVisible = 0;
    dispatch->savedGameSelectedRow = -1;
    WindowsStartupDispatchOpenFileDialog(dispatch, 1);
}

static void MapDialogOpenLoad(WindowsStartupDispatch *dispatch);
static void MapDialogValidateAndOpenSave(WindowsStartupDispatch *dispatch);

void WindowsStartupDispatchOpenFileDialog(
    WindowsStartupDispatch *dispatch, int32_t mode)
{
    if (mode == FileDialogOpenMapLoad || mode == FileDialogOpenMapSave) {
        if (mode == FileDialogOpenMapLoad) MapDialogOpenLoad(dispatch);
        else MapDialogValidateAndOpenSave(dispatch);
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        return;
    }
    /* 0x00402450 clears the native 0x006059E8 tool cell; the mission runtime
       owns it while a game is loaded. */
    int32_t *const tool =
        WindowsMissionRuntimeToolCell(dispatch->missionRuntime);
    dispatch->loadSave.loadLatch = (uint32_t *)(void *)(tool != NULL ?
        tool : (int32_t *)(void *)&dispatch->fileDialogToolFallback);
    switch (mode) {
    case 1: LoadSaveEnterLoad(&dispatch->loadSave); break;
    case 2: LoadSaveEnterDelete(&dispatch->loadSave); break;
    default: LoadSaveEnterSave(&dispatch->loadSave); break;
    }
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
    /* The dialog's OK 0x00402720 is hosted; its save 0x004D4E20 and load
       0x004D5100 file owners are not, and each reports once. */
    WindowsDiagnosticLog("LostTomb: saved-game dialog opened\n");
}

static void OpenFileDialogHook(void *userData, int32_t mode)
{
    WindowsStartupDispatchOpenFileDialog(userData, mode);
}

/* 0x004D5100 over the loaded scene. A load from the main menu comes before
   any mission, so the scene is created first, as a custom map start does. */
static void ReplayLoadSavedGame(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    if (dispatch->missionRuntime == NULL)
        dispatch->missionRuntime = WindowsMissionRuntimeCreate(
            dispatch->host, &dispatch->briefing,
            &dispatch->refresh.currentWindowId);
    if (dispatch->missionRuntime != NULL) {
        (void)WindowsMissionRuntimeLoadFile(
            dispatch->missionRuntime, path);
        return;
    }
    if (dispatch->replayLoadReported != 0) return;
    dispatch->replayLoadReported = 1;
    WindowsDiagnosticLog(
        "LostTomb: saved-game load has no loaded scene\n");
}

static void ReplayLoadCustomMap(void *userData, const char *filename,
    int32_t mode)
{
    WindowsStartupDispatch *const dispatch = userData;
    /* 0x00418618: CALL 0x005405B0(0x00E37078, 0). */
    WindowsMissionRuntimeStartCustomMap(dispatch->missionRuntime,
        filename, mode);
}

/* ---- Window 13 OK 0x00402720 -----------------------------------------
   The pinned image-button table 0x005C79F0 holds four records: cancel at
   (344,335) with parameter 0, accept at (392,335) with parameter 1, both
   calling 0x00402720, and the two scroll arrows calling 0x00402980. The
   confirm is also reached when the name field reports Return, which is what
   0x004D8310 does with the shared 0x00E20998 cell. */
/* Pharaoh.exe 0x005C79F0, the four 0x24-byte records of window 13. */
static const uint32_t nativeFileDialogButtons[36] = {
    0x014f0158,0x00220022,0x016d0004,0x00000004,0x00402720,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x014f0188,0x00220022,0x016d0004,0x00000000,0x00402720,0x0051f780,0x00000001,0x00000001,0x00000000,
    0x007801d0,0x00220022,0x016d0004,0x00000008,0x00402980,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x012c01d0,0x00220022,0x016d0004,0x0000000c,0x00402980,0x0051f780,0x00000001,0x00000001,0x00000000,
};

static void HostFileDialogConfirm(WindowsStartupDispatch *dispatch,
    int32_t parameter);

/* The callbacks of 0x005C79F0 with the record parameter 0x00D3B198; the right
   callback 0x0051F780 is the empty native RET. */
static void FileDialogButtonAction(void *userData, uint32_t action)
{
    WindowsStartupDispatch *const dispatch = userData;
    const int32_t parameter =
        (int32_t)dispatch->fileDialogButtonInput.primaryParameter;
    dispatch->host->buttonParameter = parameter;
    if (action == UINT32_C(0x00402720)) {
        HostFileDialogConfirm(dispatch, parameter);
    } else if (action == UINT32_C(0x00402980)) {
        WindowsStartupDispatchScrollFileList(dispatch, parameter);
    }
}

void WindowsStartupDispatchScrollFileList(
    WindowsStartupDispatch *dispatch, int32_t direction)
{
    if (LoadDialogScroll(direction, dispatch->savedGameFiles.count,
            &dispatch->savedGameFirstVisible,
            &dispatch->savedGameErrorCountdown) != 0) {
        dispatch->host->graphics.redrawRequested = 1;
    }
}

void WindowsStartupDispatchScrollMapList(
    WindowsStartupDispatch *dispatch, int32_t direction)
{
    if (CustomMapSelectionScroll(&dispatch->customMapSelection,
            direction) != 0) {
        dispatch->host->graphics.redrawRequested = 1;
    }
}

void WindowsStartupDispatchScrollPlayerList(
    WindowsStartupDispatch *dispatch, int32_t direction)
{
    PlayerSelectionScroll(&dispatch->playerSelection, direction);
}

static void ConfirmRemoveExtension(void *userData, char *name)
{
    (void)userData;
    FileRemoveExtension(name);
}

static void ConfirmAppendExtension(void *userData, char *name)
{
    WindowsStartupDispatch *const dispatch = userData;
    FileAppendExtension(&dispatch->host->filePath, name);
}

static const char *ConfirmPlayerDirectory(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    return PlayerDirectoryPath(dispatch->fileDialogDirectory,
        dispatch->playerSelection.playerName);
}

static int32_t ConfirmFileExists(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    const FileExistsMediaFallbackContext files = {
        &dispatch->host->fileSize, &dispatch->host->mediaRoot,
        &dispatch->host->directoryReset
    };
    return FileExistsWithMediaFallback(&files, path);
}

static void ConfirmCloseSound(void *userData, int32_t channel)
{
    WindowsStartupDispatch *const dispatch = userData;
    DigitalSoundStreamClose(&dispatch->host->sound.state,
        (uint32_t)channel, &dispatch->host->sound.streamOperations);
}

static void ConfirmDeleteSave(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    const SaveDeleteLive live = {
        &dispatch->host->crtError, &dispatch->fileSelector,
        dispatch->fileDialogDirectory,
        dispatch->playerSelection.playerName, "\\*.sav"
    };
    (void)SaveDeleteRefresh(&live, path);
}

/* fopen 0x00561A0A: the open file, or NULL. */
static void *ConfirmOpenFile(void *userData, const char *path,
                               const char *mode)
{
    FILE *handle = NULL;
    (void)userData;
    if (fopen_s(&handle, path, mode) != 0) return NULL;
    return handle;
}

/* fclose 0x00561994. */
static int32_t ConfirmCloseFile(void *userData, void *file)
{
    (void)userData;
    return fclose((FILE *)file);
}

static void ConfirmSelectText(void *userData, int32_t group, int32_t entry)
{
    (void)ExitBoxSelectText(userData, group, entry);
}

static void ConfirmSelectTextSecondary(void *userData, int32_t group,
    int32_t entry)
{
    WindowsStartupDispatch *const dispatch = userData;
    dispatch->fileDialogSecondaryText =
        ExitBoxSelectText(userData, group, entry);
}

static int32_t ConfirmMessageBox(void *userData, const char *title,
    const char *body, uint32_t type)
{
    return FrontMenuShowExitBox(userData, title, body, type);
}

/* ---- The editor's map file dialog, window 16 -------------------------
   0x00409580 (Load map) and 0x00409830 (Save map, after its validation)
   open it over the list cells of window 13; its OK is 0x004099B0. */
/* Pharaoh.exe 0x005C7A80, the four 0x24-byte records of window 16: accept
   (parameter 1) and cancel (0) on 0x004099B0, then the scroll arrows. */
enum { MapDialogActionCallback = 0x004099B0, FileListScrollCallback = 0x00402980 };
static const uint32_t nativeMapDialogButtons[36] = {
    0x014f0158,0x00220022,0x016d0004,0x00000000,MapDialogActionCallback,0x0051f780,0x00000001,0x00000001,0x00000000,
    0x014f0188,0x00220022,0x016d0004,0x00000004,MapDialogActionCallback,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x007801d0,0x00220022,0x016d0004,0x00000008,FileListScrollCallback,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x012c01d0,0x00220022,0x016d0004,0x0000000c,FileListScrollCallback,0x0051f780,0x00000001,0x00000001,0x00000000,
};

/* The map name 0x00E37078 is the loaded scene's cell: text field 4, which
   0x00540B50 sets up like field 2, and the row choice 0x00402A80 for a
   window other than 13 write it. NULL without a scene. */
static char *MapDialogName(WindowsStartupDispatch *dispatch)
{
    char *const cell =
        WindowsMissionRuntimeMapNameCell(dispatch->missionRuntime);
    TextInputState *const input = &dispatch->host->textInput;
    if (cell == NULL) return NULL;
    if (input->textBuffers[StartupTextFieldMapName] != cell) {
        TextInputFieldInitialize(input, StartupTextFieldMapName,
            cell, 32, 280, 1, dispatch->host->spriteTags[634].imageIndex);
    }
    dispatch->loadSave.alternateName = (uint32_t *)(void *)cell;
    return cell;
}

static void MapDialogInitializeFiles(void *userData, uint8_t maps) /* 0x004CDFF0 */
{
    WindowsStartupDispatch *const dispatch = userData;
    FileSelectorInitialize(&dispatch->fileSelector, maps);
}

/* 0x00409580: the map list, window 16 in load mode. */
static void MapDialogOpenLoad(WindowsStartupDispatch *dispatch)
{
    SettingsActionState ui;
    MenuSystemState menu;
    if (MapDialogName(dispatch) == NULL) return;
    memset(&ui, 0, sizeof ui);
    memset(&menu, 0, sizeof menu);
    ui.currentWindow = dispatch->refresh.currentWindowId;
    ui.redrawRequested = dispatch->host->graphics.redrawRequested;
    menu.ui = &ui;
    menu.userData = dispatch;
    menu.initializeFileSelector = MapDialogInitializeFiles;
    MenuCustomMapsOpen(&menu);
    *dispatch->host->textInput.returnPressed = (int32_t)menu.fileSelectionState;
    dispatch->fileDialogMode = menu.mapSelectionActive;
    dispatch->mapDialogUnreadCell = menu.fileDialogLatch;
    dispatch->refresh.currentWindowId = ui.currentWindow;
    dispatch->host->graphics.redrawRequested = ui.redrawRequested;
}

static void ConfirmSelectText(void *userData, int32_t group, int32_t entry);
static void ConfirmSelectTextSecondary(void *userData, int32_t group,
    int32_t entry);
static int32_t ConfirmMessageBox(void *userData, const char *title,
    const char *body, uint32_t type);

static bool MapDialogFoodKindsValid(void *userData) /* 0x00409820 */
{
    WindowsStartupDispatch *const dispatch = userData;
    const MissionScene *const scene =
        WindowsMissionRuntimeScene(dispatch->missionRuntime);
    const SavedSceneStorage *const saved =
        scene != NULL ? MissionSceneStorage(scene) : NULL;
    return saved != NULL && EmpireEditorFoodKindsValid(
        (const EmpireObjectRecord *)(const void *)saved->view.empireObjects);
}

/* 0x00409830: the first failed rule shows its message; a valid map opens
   window 16 in save mode. */
static void MapDialogValidateAndOpenSave(WindowsStartupDispatch *dispatch)
{
    WindowsStartupHost *const host = dispatch->host;
    const EditorValidationOperations operations = {
        .userData = dispatch, .selectText = ConfirmSelectText,
        .selectTextSecondary = ConfirmSelectTextSecondary,
        .messageBox = ConfirmMessageBox,
        .foodKindsValid = MapDialogFoodKindsValid,
        .initializeFileSelector = MapDialogInitializeFiles};
    EditorValidationMap map;
    memset(&map, 0, sizeof map);
    if (MapDialogName(dispatch) == NULL ||
        !WindowsMissionRuntimeBindMapValidation(dispatch->missionRuntime, &map)) {
        WindowsDiagnosticLog("LostTomb: map validation 0x00409830 unbound\n");
        return;
    }
    map.currentText = &host->textSelection.current;
    map.secondaryText = &dispatch->fileDialogSecondaryText;
    map.inputPending = (uint32_t *)(void *)host->textInput.returnPressed;
    map.currentWindow = &dispatch->refresh.currentWindowId;
    map.dialogMode = &dispatch->fileDialogMode;
    map.finalState = &dispatch->mapDialogUnreadCell;
    map.redraw = &host->graphics.redrawRequested;
    map.operations = &operations;
    EditorValidateAndCommit(&map);
}

static void ConfirmRemoveExtension(void *userData, char *name);
static void ConfirmAppendExtension(void *userData, char *name);
static int32_t ConfirmFileExists(void *userData, const char *path);

static void MapDialogCopyExtension(void *userData, const char *source,
    char *destination, int32_t count) /* 0x004CBEA0 */
{
    (void)userData;
    MemoryCopyForward((const unsigned char *)source,
        (unsigned char *)destination, count);
}

static void MapDialogLoad(void *userData) /* 0x004DE600 */
{
    WindowsStartupDispatch *const dispatch = userData;
    if (!WindowsMissionRuntimeLoadMap(dispatch->missionRuntime))
        WindowsDiagnosticLog("LostTomb: map load 0x004DE600 unbound\n");
    else WindowsDiagnosticLog("LostTomb: editor map loaded\n");
}

static void MapDialogSave(void *userData, const char *path) /* 0x004D5520 */
{
    WindowsStartupDispatch *const dispatch = userData;
    char line[160];
    const int32_t result =
        WindowsMissionRuntimeSaveMap(dispatch->missionRuntime, path);
    (void)snprintf(line, sizeof line, "LostTomb: editor map save %s -> %d\n",
        path, (int)result);
    WindowsDiagnosticLog(line);
}

/* 0x004099B0 with the button parameter 0x00D3B198. */
static void MapDialogAccept(WindowsStartupDispatch *dispatch, int32_t parameter)
{
    WindowsStartupHost *const host = dispatch->host;
    char *const name = MapDialogName(dispatch);
    EditorMapDialogContext context;
    if (name == NULL) return;
    host->buttonParameter = parameter;
    context = (EditorMapDialogContext){
        .buttonParameter = (const uint32_t *)(const void *)&host->buttonParameter,
        .windowRedrawRequested = &host->graphics.redrawRequested,
        .currentWindowId = &dispatch->refresh.currentWindowId,
        .mapName = name, .normalizeName = ConfirmRemoveExtension,
        .setExtension = MapDialogCopyExtension,
        .extension = "map",                       /* 0x00576274 */
        .fileName = host->filePath.extension,   /* 0x00E38AEC */
        .finalizeName = ConfirmAppendExtension,
        .pathPrefix = "maps\\",                  /* 0x0057626C */
        .dialogType = &dispatch->fileDialogMode,
        .fileExists = ConfirmFileExists,
        .errorFrames = &dispatch->savedGameErrorCountdown,
        .loadScenario = MapDialogLoad, .loadMapMetadata = MapDialogSave,
        .userData = dispatch};
    EditorMapDialogAction(&context);
    host->currentWindowId = dispatch->refresh.currentWindowId;
}

static void MapDialogButtonAction(void *userData, uint32_t action)
{
    WindowsStartupDispatch *const dispatch = userData;
    const int32_t parameter =
        (int32_t)dispatch->fileDialogButtonInput.primaryParameter;
    dispatch->host->buttonParameter = parameter;
    if (action == (uint32_t)MapDialogActionCallback) {
        MapDialogAccept(dispatch, parameter);
    } else if (action == (uint32_t)FileListScrollCallback) {
        WindowsStartupDispatchScrollFileList(dispatch, parameter);
    }
}

/* 0x004D4E20 over the loaded scene. Without a mission there is no scene to
   write, which the native dialog cannot reach either; that reports once. */
static void ConfirmSaveGame(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    if (dispatch->missionRuntime != NULL) {
        (void)WindowsMissionRuntimeSaveFile(
            dispatch->missionRuntime, path);
        return;
    }
    if (dispatch->fileDialogSaveReported != 0) return;
    dispatch->fileDialogSaveReported = 1;
    WindowsDiagnosticLog(
        "LostTomb: saved-game write has no loaded scene\n");
}

/* 0x00516A20 builds "save\<player name>.dat" into 0x00EADDA0 from the name
   cell 0x00E38E74 and returns that buffer; it is the profile path, not the
   replay path 0x00700998 the caller filled just before. */
static const char *ConfirmRecordPath(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    return PlayerRecordPath(dispatch->fileDialogRecordPath,
        dispatch->playerSelection.playerName);
}

/* 0x0041BAE0 on the campaign index 0x006FDD08. The host keeps the loaded
   campaign and the runtime copy the missions read; both unlock. */
void WindowsStartupHostUnlockCampaign(WindowsStartupHost *host)
{
    CampaignUnlockAll(&host->campaign.index);
    CampaignUnlockAll(&host->campaignIndex);
}

/* 0x00516A20 (the profile path from the name cell 0x00E38E74) and
   0x0041B8A0 (the profile write). */
void WindowsStartupHostSaveProfile(WindowsStartupHost *host)
{
    char path[260];
    PlayerRecordPath(path, host->settings.playerName);
    (void)CampaignProfileSave(&host->campaign, &campaignProfileFiles, path);
}

/* 0x0041B8A0 over the campaign 0x006FDD08 and its 12-word tail. */
static void ConfirmSaveProfile(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    (void)CampaignProfileSave(&dispatch->host->campaign,
        &campaignProfileFiles, path);
}

static void HostFileDialogConfirm(WindowsStartupDispatch *dispatch,
    int32_t parameter)
{
    WindowsStartupHost *const host = dispatch->host;
    /* 0x007056B8 belongs to the city tooltip while a game is up. */
    int32_t *const tooltipFocus =
        WindowsCityUiTooltipFocusCell(host);
    uint8_t *const replay =
        WindowsMissionRuntimeReplayCell(dispatch->missionRuntime);
    const FileDialogConfirmOperations operations = {
        dispatch, ConfirmRemoveExtension, ConfirmAppendExtension,
        ConfirmPlayerDirectory, ConfirmFileExists, ConfirmCloseSound,
        ReplayLoadSavedGame, ConfirmDeleteSave, ConfirmOpenFile,
        ConfirmCloseFile,
        ConfirmSelectText, ConfirmSelectTextSecondary,
        ConfirmMessageBox, ConfirmSaveGame, ConfirmRecordPath,
        ConfirmSaveProfile
    };
    FileDialogConfirmContext context;

    host->buttonParameter = parameter;
    context.button = &host->buttonParameter;
    context.readMode = "r";
    context.focusA = &dispatch->fileDialogFocus7056c4;
    context.focusB = &dispatch->fileDialogFocus7056c8;
    context.focusC = tooltipFocus != NULL ? tooltipFocus :
        &dispatch->fileDialogFocus7056b8;
    context.focusD = &dispatch->fileDialogFocus7056c0;
    context.lastWindow = &dispatch->refresh.currentWindowId;
    context.previousWindow = (const uint8_t *)(const void *)
        &dispatch->menuLoadReturnWindow;
    context.redraw = &host->graphics.redrawRequested;
    context.fileName = (char *)(void *)dispatch->fileDialogName;
    context.extension = host->filePath.extension;
    context.mode = &dispatch->fileDialogMode;
    context.error = &dispatch->savedGameErrorCountdown;
    context.currentText = &host->textSelection.current;
    context.secondaryText = &dispatch->fileDialogSecondaryText;
    context.campaignReplay = replay != NULL ? replay :
        &dispatch->fileDialogReplayFallback;
    context.replayPath = dispatch->fileDialogReplayPath;
    context.lastFile = dispatch->fileDialogLastName;
    FileDialogConfirm(&context, &operations);
    host->currentWindowId = dispatch->refresh.currentWindowId;
}

static void ReplayBeginBriefing(void *userData)
{
    CampaignMenuBeginBriefing(userData);
}

static void ReplayShowMainMenu(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    WindowsStartupHost *const host = dispatch->host;
    if (host->openMainMenu == NULL) return;
    host->openMainMenu(host->openMainMenuUser);
    dispatch->refresh.currentWindowId = host->currentWindowId;
}

static const char *ReplayPlayerDirectory(void *userData)
{
    WindowsStartupDispatch *dispatch = userData;
    return PlayerDirectoryPath(dispatch->fileDialogDirectory,
        dispatch->playerSelection.playerName);
}

static void *ReplayOpenFile(void *userData, const char *path,
    const char *mode)
{
    return MainMenuOpenFile(userData, path, mode);
}

static void ReplayCloseFile(void *userData, void *file)
{
    (void)MainMenuCloseFile(userData, file);
}

/* File row 2 (native 0x00418510). Its globals: 0x00E38EBC scenario mode,
   0x006059E8 pending load, 0x007027B4 game-is-replay, 0x006FDCB4 briefing,
   0x00605A3C and 0x006DE515 selection, 0x00E37078 custom-map name,
   0x00E38DDA window and 0x00E38DCA redraw; the save path comes from
   0x005169C0. */
void WindowsStartupDispatchMissionReplay(
    WindowsStartupDispatch *dispatch)
{
    int32_t *const tool =
        WindowsMissionRuntimeToolCell(dispatch->missionRuntime);
    uint8_t *const replay =
        WindowsMissionRuntimeReplayCell(dispatch->missionRuntime);
    const char *const mapName =
        WindowsMissionRuntimeMapNameCell(dispatch->missionRuntime);
    if (replay == NULL) {
        WindowsDiagnosticLog(
            "LostTomb: replay row has no loaded scene for 0x007027B4\n");
        return;
    }
    MissionReplayState state = {
        .scenarioMode = dispatch->host->settings.isCustomScenario,
        .gameIsReplay = replay,
        /* 0x00E37078: the loaded game's map name, which a saved game
           restores; the dialog copy stands in only before a scene loads. */
        .scenarioFilename = mapName != NULL ? mapName :
            (const char *)(const void *)dispatch->fileDialogAlternateName,
        .pendingLoad = (uint32_t *)(void *)(tool != NULL ? tool :
            (int32_t *)(void *)&dispatch->fileDialogToolFallback),
        .briefingFlag = &dispatch->missionBriefingFlag6fdcb4,
        .selectionFlag = dispatch->menuSelectionFlag605a3c,
        .selectionByte = &dispatch->menuSelectionFlag6de515,
        .currentWindowId = &dispatch->refresh.currentWindowId,
        .redrawRequested = &dispatch->host->graphics.redrawRequested
    };
    const MissionReplayOperations operations = {
        .userData = dispatch,
        .openFile = ReplayOpenFile,
        .closeFile = ReplayCloseFile,
        .loadSavedGame = ReplayLoadSavedGame,
        .showMainMenu = ReplayShowMainMenu,
        .beginBriefing = ReplayBeginBriefing,
        .loadCustomMap = ReplayLoadCustomMap,
        .playerDirectory = ReplayPlayerDirectory
    };
    MissionReplay(&state, &operations);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

/* ---- 0x00418640: the won mission's result screen 0x33 advances ---- */
static const char *AdvanceRecordPath(void *userData) /* 0x00516A20 */
{
    WindowsStartupDispatch *const dispatch = userData;
    return PlayerRecordPath(dispatch->missionAdvanceProfilePath,
        dispatch->host->settings.playerName);
}

static uint8_t AdvanceSaveProfile(void *campaign, const char *path) /* 0x0041B8A0 */
{
    return CampaignProfileSave(campaign, &campaignProfileFiles, path);
}

static void AdvanceSelectText(void *userData, int32_t group, int32_t entry)
{
    (void)ExitBoxSelectText(userData, group, entry); /* 0x004CC110 */
}

static void AdvanceStoreRecords(void *userData) /* 0x004188F0 */
{
    WindowsStartupDispatch *const dispatch = userData;
    WindowsStartupHost *const host = dispatch->host;
    const MissionScene *const scene =
        WindowsMissionRuntimeScene(dispatch->missionRuntime);
    MissionRecordsState *const records =
        WindowsMissionRuntimeMissionRecords(dispatch->missionRuntime);
    MissionSpecialPositions *const positions =
        WindowsMissionRuntimeSpecialPositions(dispatch->missionRuntime);
    if (scene == NULL || records == NULL || positions == NULL) return;
    const SavedSceneStorage *const saved = MissionSceneStorage(scene);
    const ScenarioPlayerRuntime *const player =
        &saved->view.players[*saved->view.currentPlayer];
    const MissionMonumentRecord *const formations =
        SavedSceneNativeAddress(saved, 0x00bcb9c8u, 50u * 0x90u);
    MissionRecordState state = {
        .settings = &host->settings,
        .storedPersonalSavings = (uint32_t *)(void *)&records->finished.savings,
        .monuments = formations, .monumentCount = 50,
        .buildings = (const MissionBuildingRecord *)(const void *)saved->view.buildings,
        .buildingCount = 4000,
        .winners = (MissionWinner *)(void *)records->finished.legions, /* 0x006FDCBC */
        .specialPositions = positions,
        .currentText = (const char *const *)&host->textSelection.current,
        .campaign = &host->campaign
    };
    const MissionRecordOperations operations = {
        dispatch, AdvanceSelectText, AdvanceRecordPath, AdvanceSaveProfile
    };
    if (formations == NULL) return;
    state.currentPersonalSavings = (uint32_t)player->personalSavings; /* 0x00EA5CC0 */
    MissionRecordsStore(&state, &operations);
}

static void AdvanceShowMapSelection(void *userData) { HostMapSelectionShow(userData); }

/* The continue 0x00418220 of window 0x34 reaches 0x004188F0 and 0x004181E0. */
static void MissionChoiceStoreRecords(void *userData)
{
    AdvanceStoreRecords(userData);
}

static void MissionChoiceBeginBriefing(void *userData)
{
    CampaignMenuBeginBriefing(userData);
}

static void AdvancePlayVideo(void *player, const char *path, int32_t x, int32_t y)
{
    (void)CampaignMenuPlayVideo(player, path, x, y); /* 0x00413580 */
}

static void MissionAdvanceHook(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    WindowsStartupHost *const host = dispatch->host;
    const MissionScene *const scene =
        WindowsMissionRuntimeScene(dispatch->missionRuntime);
    uint8_t *const replay =
        WindowsMissionRuntimeReplayCell(dispatch->missionRuntime);
    if (scene == NULL || replay == NULL) {
        WindowsDiagnosticLog("LostTomb: mission advance has no loaded scene\n");
        return;
    }
    const SavedSceneStorage *const saved = MissionSceneStorage(scene);
    ScenarioPlayerRuntime *const player =
        &saved->view.players[*saved->view.currentPlayer];
    uint32_t *const undo = MissionSceneUndo(scene)->available; /* 0x00BC9694 */
    uint32_t *const overlay = SavedSceneNativeAddress(saved, 0x00e94e0cu, 4);
    uint32_t unusedA = 0, unusedB = 0;
    const uint32_t kingdom = (uint32_t)player->kingdomRating; /* 0x00EA5B48 */
    const uint32_t savings = (uint32_t)player->personalSavings; /* 0x00EA5CC0 */
    MissionAdvanceState state = {
        .index = &host->campaign.index, .settings = &host->settings,
        .currentCityValueA = kingdom, .currentCityValueB = savings,
        .lastCityValueA = (uint32_t *)(void *)&host->settings.startingFavor,
        .lastCityValueB = (uint32_t *)(void *)&host->settings.personalSavingsLastMission,
        .missionRunCount = (uint32_t *)(void *)&host->settings.currentMissionId,
        .scenarioMode = host->settings.isCustomScenario,
        .gameIsReplay = replay,
        .cityEndValues = (uint32_t *)(void *)&player->countdownActive, /* 0x00EA5D40 */
        .selectionFlag = dispatch->menuSelectionFlag605a3c,
        .selectionByte = &dispatch->menuSelectionFlag6de515,
        .mapCampaignMode = (uint32_t *)(void *)&dispatch->customMapSelection.mapList,
        .mapMode = &dispatch->menuMapMode704dac,
        .selectedChoice = &host->campaignStatus,
        .latestPeriod = &dispatch->menuField7027b0,
        .selectedPeriod = &dispatch->menuField7027ac,
        .campaignMenuMode = &dispatch->menuCampaignMode6fdc98,
        .currentWindowId = &dispatch->refresh.currentWindowId,
        .redrawRequested = &host->graphics.redrawRequested,
        .simulationFlagA = undo != NULL ? undo : &unusedA,
        .simulationFlagB = overlay != NULL ? overlay : &unusedB,
        .screenWidth = host->graphics.screenWidth,
        .screenHeight = host->graphics.screenHeight,
        .campaign = &host->campaign,
        .buildings = (const MissionBuildingRecord *)(const void *)saved->view.buildings,
        .buildingCount = 4000,
        .specialPositions = WindowsMissionRuntimeSpecialPositions(
            dispatch->missionRuntime),
        .videoPlayer = dispatch,
        .winMovieSmall = "Binks\\low\\win_grand_small.bik",  /* 0x0057BFF8 */
        .winMovieBig = "Binks\\high\\win_grand_big.bik"      /* 0x0057BFD8 */
    };
    const MissionAdvanceOperations operations = {
        .userData = dispatch, .recordPath = AdvanceRecordPath,
        .saveProfile = AdvanceSaveProfile, .storeMissionRecords = AdvanceStoreRecords,
        .showMapSelection = AdvanceShowMapSelection,
        .beginBriefing = CampaignMenuBeginBriefing,
        .playVideo = AdvancePlayVideo, .showMainMenu = ReplayShowMainMenu
    };
    {
        char line[96];
        (void)snprintf(line, sizeof line, "LostTomb: mission advance (replay %u, link %d)\n",
            (unsigned)*replay, (int)host->settings.campaignLink);
        WindowsDiagnosticLog(line);
    }
    MissionAdvance(&state, &operations);
    /* The briefing reads the working copy of the index the profile saved. */
    host->campaignIndex = host->campaign.index;
    host->currentWindowId = dispatch->refresh.currentWindowId;
}

static int32_t ReplayCustomMapExists(void *userData, const char *path)
{
    WindowsStartupDispatch *const dispatch = userData;
    const FileExistsMediaFallbackContext files = {
        &dispatch->host->fileSize, &dispatch->host->mediaRoot,
        &dispatch->host->directoryReset
    };
    const MapFileExistsContext context = {
        &dispatch->host->filePath, &files, "map" /* 0x00576274 */
    };
    char copy[100];
    (void)strncpy_s(copy, sizeof copy, path, _TRUNCATE);
    return ScenarioMapExists(&context, copy) ? 1 : 0;
}

static void *ReplayAvailableOpen(void *userData, const char *path,
    const char *mode)
{
    return ReplayOpenFile(userData, path, mode);
}

static int32_t ReplayAvailableClose(void *userData, void *file)
{
    ReplayCloseFile(userData, file);
    return 0;
}

/* 0x004183D0: a custom map needs its map file, a replayed campaign mission
   its replay autosave. */
static uint8_t MissionReplayAvailableHook(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    const char *const mapName =
        WindowsMissionRuntimeMapNameCell(dispatch->missionRuntime);
    const MissionReplayAvailabilityState state = {
        .scenarioMode = (int32_t)dispatch->host->settings.isCustomScenario,
        .gameIsReplay = *GameIsReplayCell(dispatch),
        .scenarioFilename = mapName != NULL ? mapName : dispatch->host->scenarioName,
        .mapsPrefix = "maps\\",                /* 0x0057626C */
        .pathSeparator = "\\",                 /* 0x005761D0 */
        .replaySaveName = "autosave_replay.sav",  /* 0x0057BFC4 */
        .readMode = "rb"                           /* 0x005763BC */
    };
    const MissionReplayAvailabilityOperations operations = {
        dispatch, ReplayCustomMapExists, ReplayPlayerDirectory,
        ReplayAvailableOpen, ReplayAvailableClose
    };
    return MissionReplayAvailable(&state, &operations);
}

static void MissionReplayHook(void *userData)
{
    WindowsStartupDispatchMissionReplay(userData);
}

static void DispatchMainMenuAction(
    WindowsStartupDispatch *dispatch, int32_t action)
{
    MainMenuActionState state = { 0 };
    const MainMenuActionOperations operations = {
        dispatch, MainMenuStopSound, NULL,
        MainMenuHasCampaignHistory, MainMenuConfirmCampaignRestart,
        MainMenuOpenMapSelection, MainMenuOpenSavedGameDialog,
        FrontMenuOpenPlayerSelection
    };
    const MainMenuActionContext context = {
        &state, &operations, dispatch->host->campaign.savedGamePath
    };

    /* Loading an existing selected save requires the native save-state reader,
       which has no typed owner in restore/clean yet. */
    if (action == 0 &&
        dispatch->mainMenuWindow.selectedSaveAvailable != 0) return;

    state.windowState = &dispatch->mainMenuWindow;
    state.currentWindowId = &dispatch->refresh.currentWindowId;
    state.redrawRequested = &dispatch->host->graphics.redrawRequested;
    state.selectionFlag605a3c = dispatch->menuSelectionFlag605a3c;
    state.selectionFlag6de515 = &dispatch->menuSelectionFlag6de515;
    state.mainMenuField7027ac = &dispatch->menuField7027ac;
    state.mainMenuField7027b0 = &dispatch->menuField7027b0;
    state.campaignMode6fdc98 = &dispatch->menuCampaignMode6fdc98;
    state.campaignModeE38ebc = (uint32_t *)(void *)&dispatch->host->settings.isCustomScenario;
    state.mapMode704dac = &dispatch->menuMapMode704dac;
    state.mapChanged704db0 = (uint32_t *)(void *)&dispatch->customMapSelection.mapList;
    state.loadDialogReturnWindow = &dispatch->menuLoadReturnWindow;
    MainMenuDispatchAction(&context, action);
    if (action == 4 && dispatch->playerProfileFiles.count == 0) {
        dispatch->refresh.currentWindowId = WindowNameInput;
    }
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

static void DispatchFrontMenuAction(
    WindowsStartupDispatch *dispatch, int32_t action)
{
    GenericButtonInputState inputState = { 0 };
    FrontMenuActionState state = { 0 };
    const FrontMenuActionOperations operations = {
        dispatch,
        FrontMenuOpenPlayerSelection,
        FrontMenuShowWindow,
        FrontMenuShellExecute,
        FrontMenuOpenCustomMaps,
        FrontMenuOpenHighScores,
        FrontMenuPostMessage
    };
    FrontMenuActionContext context;

    inputState.selectedPrimaryParameter = action;
    state.inputState = &inputState;
    state.actionActive = &dispatch->frontMenuActionActive;
    state.menuActionReset = &dispatch->frontMenuActionReset;
    state.continueCampaignPending = &dispatch->continueCampaignPending;
    /* 0x00E38EBC is the settings' scenario mode the start 0x005405B0 reads,
       as the main menu's custom-map row binds it. */
    state.campaignFlowMode =
        (uint32_t *)(void *)&dispatch->host->settings.isCustomScenario;
    state.mapSelectionReturnsToFrontMenu =
        dispatch->menuSelectionFlag605a3c;
    state.saveSelectionMode = &dispatch->saveSelectionMode;
    state.mapSelectionCampaignMode = (uint32_t *)(void *)&dispatch->customMapSelection.mapList;
    state.mapSelectionMode = &dispatch->menuMapMode704dac;
    state.currentWindowId = &dispatch->refresh.currentWindowId;
    state.window = &dispatch->host->windowStartup.window.window;
    state.openOperation = "open";
    state.supportWebsite = "www.gog.com";
    context.state = &state;
    context.operations = &operations;
    dispatch->frontMenuActionActive = 1;
    FrontMenuDispatchAction(&context);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
}

static void OpenMainMenuHook(void *userData)
{
    OpenSelectedPlayerMenu(userData);
}

/* File row 0 (0x004023A0) in entry mode 1 opens 0x00516BB0 and 0x00516990. */
/* The window 0x00538CD0 stores while its box is up. */
/* One frame of the modal box for an owner that runs 0x00538CD0 itself; the
   box is the exit box, so the escape key does not open a second one. */
static int32_t ModalBoxRunFrame(void *userData, const char *title,
    const char *body, uint32_t type)
{
    WindowsStartupDispatch *const dispatch = userData;
    int32_t result;
    dispatch->exitMessageBoxActive = 1;
    dispatch->host->currentWindowId = WindowModalMessageBox;
    result = ExitBoxRunFrame(userData, title, body, type);
    if (result != -1) dispatch->exitMessageBoxActive = 0;
    return result;
}

/* The editor's empire button 0x00409FA0 shows 0x00538CD0 at 640x480. */
static void BindModalBox(WindowsStartupDispatch *dispatch)
{
    MessageBoxState *const box = &dispatch->exitMessageBox;
    if (dispatch->exitMessageBoxActive == 0) {
        memset(box, 0, sizeof(*box));
        box->screenWidth = dispatch->host->graphics.renderWidth;
        box->screenHeight = dispatch->host->graphics.renderHeight;
        box->titleFont = 640;
        box->bodyFont = 635;
        box->titleDrawFont = 641;
        dispatch->messageBoxDisplayUnavailable = 0;
        dispatch->messageBoxDisplayReady = 1;
    }
    dispatch->modalBox = (MessageBoxModalState){ .box = box,
        .currentWindowId = &dispatch->refresh.currentWindowId,
        .redrawRequest = &dispatch->host->graphics.redrawRequested,
        .postCloseRequested = &dispatch->exitPostCloseRequested,
        .displayUnavailable = &dispatch->messageBoxDisplayUnavailable,
        .displayReady = &dispatch->messageBoxDisplayReady };
    dispatch->modalBoxOperations = (MessageBoxModalOperations){
        .userData = dispatch, .hasMessage = ExitBoxHasMessage,
        .getTranslateDispatch = ExitBoxGetDispatchMessage,
        .waitMessage = ExitBoxWaitMessage, .runFrame = ModalBoxRunFrame,
        .postClose = ExitBoxPostClose };
    WindowsMissionRuntimeBindMessageBox(dispatch->missionRuntime,
        &dispatch->modalBox, &dispatch->modalBoxOperations);
    /* The message dialog close 0x004C7F30 stops the window video 0x00539170. */
    WindowsMissionRuntimeBindMessageVideo(dispatch->missionRuntime,
        &dispatch->video, &dispatch->movieStop);
}

static void BindRestartHooks(WindowsStartupDispatch *dispatch)
{
    BindModalBox(dispatch);
    WindowsMenuRestartCells *const cells =
        WindowsCityUiRestartCells(dispatch->host);
    if (cells == NULL) return;
    cells->openPlayerSelection = FrontMenuOpenPlayerSelection;
    cells->openSelectedPlayerMenu = OpenMainMenuHook;
    cells->frontEndUser = dispatch;
}

int32_t WindowsStartupDispatchBind(
    WindowsStartupDispatch *dispatch, WindowsStartupHost *host)
{
    memset(dispatch, 0, sizeof(*dispatch));
    dispatch->host = host;
    dispatch->menuSelectionFlag605a3c = &host->editorFlag605a3c;
    host->openMainMenu = OpenMainMenuHook;
    host->openMainMenuUser = dispatch;
    host->nativeForceRefresh = &dispatch->refresh.forceRefresh;
    host->gameInput = &dispatch->gameInput;
    WindowsDisplayModeBind(host, &dispatch->refresh.currentWindowId);
    /* Native 00540B50 field1 binding, using the actual loaded small-font ID. */
    TextInputFieldInitialize(&host->textInput, 1,
        dispatch->playerSelection.playerName, 31, 104, 1,
        host->spriteTags[634].imageIndex);
    /* Native 00540B50 field 2: the saved-game dialog name buffer 00E37100,
       32 characters wide 280, which 0x00402450/40/630 activate. */
    TextInputFieldInitialize(&host->textInput, 2,
        (char *)(void *)dispatch->fileDialogName, 32, 280, 1,
        host->spriteTags[634].imageIndex);
    /* Startup 0x004149D0 puts text 9/6 into the name field 0x00E37100 and
       the last saved name 0x00E370BC; the host loaded it before this bind
       into its startup copies, so the dialog cells take it over here.
       0x00402450/40/630 then copy 0x00E370BC into the field. */
    (void)strncpy_s((char *)(void *)dispatch->fileDialogName,
        sizeof(dispatch->fileDialogName), host->defaultName2, _TRUNCATE);
    (void)strncpy_s(dispatch->fileDialogLastName,
        sizeof(dispatch->fileDialogLastName), host->defaultName3,
        _TRUNCATE);
    FileListInitialize(&dispatch->playerProfileFiles);
    FileListInitialize(&dispatch->savedGameFiles);
    /* One cell per native global of the saved-game dialog: the list 6057C8,
       the count 6059F8, the scroll 6059F4, the selection 6059F0 and the
       notice byte D3B1B3 are the cells the window 13 owner already uses. */
    dispatch->fileSelector.files = &dispatch->savedGameFiles;
    dispatch->fileSelector.fileCount = &dispatch->savedGameCount;
    dispatch->fileSelector.firstVisible =
        (uint32_t *)(void *)&dispatch->savedGameFirstVisible;
    dispatch->fileSelector.selectedFile =
        (uint32_t *)(void *)&dispatch->savedGameSelectedRow;
    dispatch->fileSelector.selectionActive =
        &dispatch->savedGameErrorCountdown;
    dispatch->fileSelector.slot6059ec = &dispatch->savedGameSlot6059ec;
    dispatch->fileSelector.slotE36efc = &dispatch->savedGameSlotE36efc;
    dispatch->fileSelector.familyDirectory = dispatch->fileDialogDirectory;
    dispatch->fileSelector.playerName = host->settings.playerName;
    dispatch->loadSave.currentScreen = &dispatch->refresh.currentWindowId;
    dispatch->loadSave.redrawRequested = &host->graphics.redrawRequested;
    dispatch->loadSave.dialogMode = &dispatch->fileDialogMode;
    dispatch->loadSave.returnScreen = &dispatch->menuLoadReturnWindow;
    dispatch->loadSave.buttonParameter =
        (const uint32_t *)(const void *)&host->buttonParameter;
    dispatch->loadSave.loadName = dispatch->fileDialogName;
    dispatch->loadSave.alternateName = dispatch->fileDialogAlternateName;
    dispatch->loadSave.defaultName = dispatch->fileDialogLastName;
    _Static_assert(sizeof(dispatch->fileDialogButtons) ==
        sizeof(nativeFileDialogButtons), "native 0x24-byte records");
    memcpy(dispatch->fileDialogButtons, nativeFileDialogButtons,
        sizeof(dispatch->fileDialogButtons));
    _Static_assert(sizeof(dispatch->mapDialogButtons) ==
        sizeof(nativeMapDialogButtons), "native 0x24-byte records");
    memcpy(dispatch->mapDialogButtons, nativeMapDialogButtons,
        sizeof(dispatch->mapDialogButtons));
    dispatch->loadSave.selector = &dispatch->fileSelector;
    dispatch->loadSave.textInput = &host->textInput;
    dispatch->playerSelection.profiles = &dispatch->playerProfileFiles;
    /* 0x00E38E74 is one cell: the player-selection editor and the save
       paths 0x005169C0/0x00516A20 read and write the settings record's own
       name, so this state holds no second copy. */
    dispatch->playerSelection.playerName = dispatch->host->settings.playerName;
    dispatch->playerSelection.selectedProfile = 0;
    dispatch->playerSelection.redraw = &dispatch->host->graphics.redrawRequested;
    dispatch->playerSelection.recordPath = dispatch->playerRecordPath;
    dispatch->playerSelection.directoryPath = dispatch->playerDirectoryPath;
    FileListInitialize(&dispatch->customMapFiles);
    dispatch->customMapSelection.files = &dispatch->customMapFiles;
    dispatch->customMapSelection.missionIds =
        dispatch->customMapMissionIds;
    dispatch->customMapFileIndex.useBuiltin =
        &dispatch->customMapSelection.mapList;
    dispatch->customMapFileIndex.builtinCount =
        &host->campaign.missionNameCount;
    dispatch->customMapSelection.fileIndex =
        &dispatch->customMapFileIndex;
    dispatch->customMapSelection.campaign = &host->campaign;
    dispatch->customMapSelection.filePaths = &host->filePath;
    dispatch->customMapSelection.selectedFile = 0;
    HighScoresBindCampaign(&dispatch->highScores,
        &host->campaign);
    WindowsStartupHostBindHighScores(host,
        &dispatch->highScoresOperations);
    host->highScores = &dispatch->highScores;
    host->highScoresOperations = &dispatch->highScoresOperations;
    host->missionAdvanceUser = dispatch;
    host->missionAdvance = MissionAdvanceHook;
    host->missionReplayUser = dispatch;
    host->missionReplay = MissionReplayHook;
    host->missionReplayAvailable = MissionReplayAvailableHook;
    host->replaySavePath = dispatch->fileDialogReplayPath;
    if (WindowsSmackerOpenLibrary(&dispatch->smacker) == 0) {
        return 0;
    }
    dispatch->smacker.graphics = &host->graphics;
    dispatch->smacker.statusState = &host->logFormatState;
    dispatch->smacker.statusOperations = &host->logFormatOperations;
    WindowsSmackerBindOperations(&dispatch->smacker,
        &dispatch->movieOpen, &dispatch->movieDraw, &dispatch->movieStop);
    dispatch->refresh.currentWindowId = host->currentWindowId;
    dispatch->refresh.lastRefreshTick = WindowsTickCountMs();
    dispatch->refreshOperations.userData = dispatch;
    dispatch->refreshOperations.timeGetTime = FrameClock;
    dispatch->refreshOperations.presentGraphics = PresentFrame;
    dispatch->refreshOperations.screenFadeStep = RefreshScreenFadeStep;
    dispatch->refreshOperations.drawSidebarBackground =
        RefreshDrawSidebarBackground;
    dispatch->refresh.screenFade = &host->graphics.surfaceContext;
    WindowsCityKeysBindLists(dispatch);
    dispatch->platformMeasurement.displayMode = host->settings.displayMode;
    dispatch->platformMeasurementOperations = (PlatformMeasurementOperations){
        dispatch, FrameClock, &dispatch->refresh, &dispatch->refreshOperations};
    PlatformMeasureSpeed(&dispatch->platformMeasurement,
        &dispatch->platformMeasurementOperations);
    host->platformCombinedElapsedMs =
        &dispatch->platformMeasurement.combinedElapsedMs;
    dispatch->entry.entryResultSlot0 = &dispatch->entryResults[0];
    dispatch->entry.entryResultSlot1 = &dispatch->entryResults[1];
    dispatch->entry.entryResultSlot2 = &dispatch->entryResults[2];
    dispatch->entry.entryResultSlot3 = &dispatch->entryResults[3];
    dispatch->entry.inputMode = &dispatch->inputMode;
    dispatch->entry.redrawRequested = &host->graphics.redrawRequested;
    dispatch->input.mouseXUi = &dispatch->mouseXUi;
    dispatch->input.mouseYUi = &dispatch->mouseYUi;
    dispatch->transition.input = &dispatch->input;
    dispatch->transition.video = &dispatch->video;
    dispatch->timedTransition.advanceInput =
        &dispatch->input.mouseRightWentUp;
    dispatch->timedTransition.currentWindowId =
        &dispatch->refresh.currentWindowId;
    dispatch->timedTransition.deadlineTick =
        &dispatch->timedTransitionDeadline;
    dispatch->timedTransition.startedTick =
        &dispatch->timedTransitionStarted;
    /* The window is the low byte of the native DWORD. */
    dispatch->timedTransition.nextWindowId =
        (const uint8_t *)&dispatch->timedTransitionNextWindow;
    dispatch->timedTransition.redrawRequested =
        &host->graphics.redrawRequested;
    dispatch->timedTransition.clockUserData = dispatch;
    dispatch->timedTransition.getTickCount = FrameClock;
    dispatch->transition.timedTransition = &dispatch->timedTransition;
    dispatch->video.redrawRequested = &host->graphics.redrawRequested;
    dispatch->highScores.originX = (host->graphics.renderWidth - 640) / 2;
    dispatch->highScores.originY = (host->graphics.renderHeight - 480) / 2;
    dispatch->highScores.titleFont = 640;
    dispatch->highScores.normalFont = 635;
    dispatch->highScores.smallFont = 634;
    dispatch->highScores.emptyFont = 636;
    dispatch->highScores.panelImageBase =
        (int32_t)host->spriteTags[284].imageIndex;
    dispatch->highScores.scrollButtonImageBase =
        (int32_t)host->spriteTags[365].imageIndex;
    dispatch->highScores.redrawRequest = &host->graphics.redrawRequested;
    dispatch->highScores.currentWindowId =
        &dispatch->refresh.currentWindowId;
    dispatch->highScores.records = dispatch->highScoreRecords;
    dispatch->highScores.textCursorX = host->textInput.drawing.cursorX;
    dispatch->highScores.scoreSuffix = " ";
    dispatch->video.graphicsRefreshState = &dispatch->refresh;
    dispatch->video.graphicsRefreshOperations = &dispatch->refreshOperations;
    dispatch->video.frontSurface = &host->graphics.primarySurface;
    dispatch->video.backSurface = &host->graphics.backBufferSurface;
    dispatch->video.lockDescription = &dispatch->movieLockDescription;
    dispatch->video.displaySurfaceFormat =
        host->graphics.surfaceContext.pixelFormat == 1 ? 0x565u : 0x555u;
    dispatch->video.audioDriver = NULL;
    memcpy(&dispatch->video.audioDriver, &host->sound.state.waveDevice,
        sizeof(host->sound.state.waveDevice));
    dispatch->video.movieAudioSetting = host->settings.soundSpeechEnabled;
    dispatch->transition.entryState = &dispatch->entry;
    dispatch->transition.screenWidth = host->graphics.screenWidth;
    dispatch->transition.screenHeight = host->graphics.screenHeight;
    dispatch->transition.displayContext = host;
    dispatch->transition.clearVideoBuffer = ClearVideoBuffer;
    host->windowVideoUser = dispatch;
    host->windowVideoMode = &dispatch->video.videoSystemState;
    host->windowVideoClear = WindowVideoClear;
    host->windowVideoStart = WindowVideoStart;
    dispatch->transition.videoOperations = &dispatch->movieOpen;
    dispatch->transition.videoStopOperations = &dispatch->movieStop;
    dispatch->transition.videoDialogOverlayActive = &dispatch->dialogActive;
    dispatch->transition.videoDialogInputUserData = dispatch;
    dispatch->transition.dispatchVideoDialogInput = VideoDialogInput;
    return 1;
}

void WindowsStartupDispatchClose(
    WindowsStartupDispatch *dispatch)
{
    if (dispatch->transition.video != NULL &&
        dispatch->transition.video->playbackActive != 0) {
        SmackerWindowVideoStop(dispatch->transition.video,
            &dispatch->movieStop);
    }
    WindowsMissionRuntimeDestroy(dispatch->missionRuntime);
    dispatch->missionRuntime = NULL;
    WindowsCityUiRelease(dispatch->host);
    WindowsGameInputClose(&dispatch->gameInput,dispatch->host);
    FileListDestroy(&dispatch->playerProfileFiles);
    FileListDestroy(&dispatch->savedGameFiles);
    FileListDestroy(&dispatch->customMapFiles);
    WindowsSmackerCloseLibrary(&dispatch->smacker);
}

/* Native 0x00516AB0, through its C translation: the clicked row is the
   button parameter the native reads. */
static void LoadClickedPlayerProfile(
    WindowsStartupDispatch *dispatch, int32_t visibleRow)
{
    PlayerProfileActions actions;

    dispatch->playerClickedRow = visibleRow;
    PlayerProfileActionsBind(dispatch, &actions);
    PlayerProfileLoadClicked(&actions);
}

void WindowsStartupDispatchMouse(
    WindowsStartupDispatch *dispatch, UINT message, LPARAM lparam)
{
    /* Diagnostic-only: a scripted mouse is the only mouse; the real cursor's
       messages would move the sample and the placement anchor between
       scripted updates. */
    if (WindowsGameInputDiagnosticMouseActive() != 0) return;
    WindowsGameInputMessage(&dispatch->gameInput,(uint32_t)message,(intptr_t)lparam);
    if (message == WM_MOUSEMOVE || message == WM_LBUTTONDOWN ||
        message == WM_RBUTTONDOWN || message == WM_LBUTTONUP || message == WM_RBUTTONUP) {
        dispatch->input.mouseX = GET_X_LPARAM(lparam);
        dispatch->input.mouseY = GET_Y_LPARAM(lparam);
    }
    if (message == WM_LBUTTONDOWN) {
        dispatch->leftPressActive = 1;
        dispatch->leftPressWindow = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 1;
        dispatch->mouseButtonState = 0xf1;
        /* Native4CF210 emits the sound once on the sampled press edge. */
    }
    if (message == WM_RBUTTONDOWN) {
        dispatch->rightPressActive = 1;
        dispatch->rightPressWindow = dispatch->refresh.currentWindowId;
        dispatch->mouseButtonState = 0xf3;
    }
    if (message == WM_LBUTTONUP) {
        if (dispatch->leftPressActive != 0 &&
            dispatch->leftPressWindow == dispatch->refresh.currentWindowId) {
            dispatch->input.mouseLeftWentUp = 1;
            dispatch->input.videoInputFlagA = 1;
        }
        dispatch->leftPressActive = 0;
        dispatch->mouseButtonState = 0xf2;
    }
    if (message == WM_RBUTTONUP) {
        if (dispatch->rightPressActive != 0 &&
            dispatch->rightPressWindow == dispatch->refresh.currentWindowId) {
            dispatch->input.mouseRightWentUp = 1;
            dispatch->input.videoInputFlagB = 1;
        }
        dispatch->rightPressActive = 0;
        dispatch->mouseButtonState = 0xf0;
        if (dispatch->rightPressWindow == WindowPlayerSelection &&
            dispatch->refresh.currentWindowId == WindowPlayerSelection) {
            dispatch->refresh.currentWindowId = WindowFrontMenu;
            dispatch->host->currentWindowId = WindowFrontMenu;
            dispatch->host->graphics.redrawRequested = 1;
            dispatch->menuFocusedButton = 0;
            dispatch->input.mouseRightWentUp = 0;
            dispatch->input.videoInputFlagB = 0;
        }
    }
}

void WindowsStartupDispatchCharacter(
    WindowsStartupDispatch *dispatch, WPARAM character)
{
    char *const name = dispatch->playerSelection.playerName;
    size_t length;

    if (dispatch->refresh.currentWindowId != WindowNameInput) return;
    if (character == '\r') {
        AcceptNewFamily(dispatch);
        return;
    }
    length = strlen(name);
    if (character == '\b') {
        if (length != 0) name[length - 1] = '\0';
    } else if (character >= 0x20 && character <= 0x7e &&
            length + 1 < PlayerNameCapacity) {
        name[length] = (char)character;
        name[length + 1] = '\0';
    } else {
        return;
    }
    dispatch->host->graphics.redrawRequested = 1;
}

void WindowsStartupDispatchEscape(
    WindowsStartupDispatch *dispatch)
{
    if (dispatch == NULL || dispatch->exitMessageBoxActive != 0) return;
    /* Native window procedure handles VK_ESCAPE before window dispatch and
       always opens the group 5 entries 0/1 quit confirmation. */
    HostFrontMenuConfirmExit(dispatch);
}

/* The view cells 0x00D3B56C/0x00D3B568/0x00D3B574/0x00D3B570 the speech
   screen centres before its draw; the menu sprite path draws without them. */
static struct {
    int32_t x, y, width, height;
} intermezzoView;

static void IntermezzoDrawImage(void *userData, int32_t image, int32_t x,
    int32_t y)
{
    WindowsStartupHostDrawImage(userData, image, x, y);
}

static void IntermezzoPlaySpeech(void *userData, const char *file)
{
    (void)WindowsStartupHostPlayMissionSpeech(userData, file);
}

static WindowsMissionMusicCells IntermezzoMusicCells(
    WindowsStartupDispatch *dispatch)
{
    if (dispatch->missionRuntime != NULL) {
        return WindowsMissionRuntimeMusicCells(
            dispatch->missionRuntime);
    }
    return (WindowsMissionMusicCells){
        &dispatch->intermezzoMusicFade, &dispatch->intermezzoSpeechFade,
        &dispatch->intermezzoSpecialMusic };
}

/* Window 4. Its background in 0x004D71C0 is the speech screen 0x0041A850
   while a redraw is due: the mission backdrop of the timed start's value
   (0 briefing, 1 still, 2 victory) and the mission speech. The foreground
   0x004D75D0 draws nothing for it; the frame tail of 0x004D6B60 steps the
   music and speech fades 0x0053B6F0. */
static void IntermezzoFrame(WindowsStartupDispatch *dispatch)
{
    enum { MissionBackdropGroup = 18 }; /* 0x00F55C44 */
    WindowsStartupHost *const host = dispatch->host;
    const WindowsMissionMusicCells music =
        IntermezzoMusicCells(dispatch);
    if (host->graphics.redrawRequested != 0) {
        int32_t screenKind;
        const int32_t backdrop =
            (int32_t)host->spriteTags[MissionBackdropGroup].imageIndex;
        memcpy(&screenKind, WindowsTimedWindowValue(),
            sizeof screenKind);
        const MissionSpeechScreenContext context = {
            .screenWidth = &host->graphics.renderWidth,
            .screenHeight = &host->graphics.renderHeight,
            .viewWidth = &intermezzoView.width,
            .viewHeight = &intermezzoView.height,
            .viewX = &intermezzoView.x, .viewY = &intermezzoView.y,
            .screenKind = &screenKind,
            .speechDisabled = &host->settings.isCustomScenario,
            .missionId = &host->settings.missionId,
            .classicCampaign = &host->settings.classicalNames,
            .backgroundImage = &backdrop,
            .speechStarted = music.musicFade,
            .speechPending = music.specialMusic,
            .redraw = &host->graphics.redrawRequested,
            .introFiles = missionIntroSpeechFiles,
            .introClassicFiles = missionIntroClassicSpeechFiles,
            .victoryFiles = missionVictorySpeechFiles,
            .victoryClassicFiles =
                missionVictoryClassicSpeechFiles
        };
        const MissionSpeechScreenOperations operations = {
            host, IntermezzoDrawImage, IntermezzoPlaySpeech };
        MissionSpeechScreenDraw(&context, &operations);
        host->graphics.redrawRequested = 0;
    }
    {
        const SoundStreamFadeContext fade = {
            &host->sound.state, &host->sound.streamOperations,
            &host->sound.ready, music.musicFade, music.speechFade };
        if (*music.musicFade != 0) SoundStreamFadeDown(&fade, 0);
        if (*music.speechFade != 0) SoundStreamFadeDown(&fade, 1);
    }
}

/* The windows 0x37..0x3A of 0x004D8310: a right release (0x00E38DF8) or a
   left press (0x00E38E03) turns the first picture to the second, makes the
   second and the third quit (0x00D3B43D, which the main loop 0x00414377
   turns into WM_CLOSE) and returns the notice to the front menu. No native
   code enters these windows; their backgrounds draw while a redraw is due
   and the foreground 0x004D75D0 draws nothing for them. */
static void EndPictureFrame(WindowsStartupDispatch *dispatch)
{
    WindowsStartupHost *const host = dispatch->host;
    const MouseUpdateState *const mouse = &dispatch->gameInput.mouse;
    uint8_t *const window = &dispatch->refresh.currentWindowId;
    if (host->graphics.redrawRequested != 0)
        WindowsStartupHostDrawEndPicture(host, *window);
    if (mouse->rightButtonReleased != 0 || mouse->leftButtonPressed != 0) {
        if (*window == WindowEndPicture1) *window = WindowEndPicture2;
        else if (*window == WindowEndNotice) *window = WindowFrontMenu;
        else (void)PostMessageA((HWND)host->windowStartup.window.window, WM_CLOSE, 0, 0);
        host->graphics.redrawRequested = 1;
    }
    host->currentWindowId = *window;
    dispatch->leftPressedThisFrame = 0;
    dispatch->input.mouseLeftWentUp = 0;
    dispatch->input.mouseRightWentUp = 0;
    GraphicsRefreshScreen(&dispatch->refresh,
        &dispatch->refreshOperations, 0);
}

static void BindCampaignHooks(WindowsStartupDispatch *dispatch)
{
    const WindowsMissionCampaignHooks hooks = {
        dispatch, MissionChoiceStoreRecords, MissionChoiceBeginBriefing };
    WindowsMissionRuntimeBindCampaignHooks(
        dispatch->missionRuntime, &hooks);
}

void WindowsStartupDispatchFrame(void *userData)
{
    WindowsStartupDispatch *const dispatch = userData;
    /* One line per window change, so a scripted run reads as a window trace
       instead of a sequence of screenshots. Logged at the top of the frame
       because several window branches return before its end. */
    if (dispatch->tracedWindow != dispatch->refresh.currentWindowId) {
        char line[96];
        (void)snprintf(line, sizeof(line), "LostTomb: window %u -> %u\n",
            (unsigned)dispatch->tracedWindow,
            (unsigned)dispatch->refresh.currentWindowId);
        dispatch->tracedWindow = dispatch->refresh.currentWindowId;
        WindowsDiagnosticLog(line);
    }
    if (dispatch->missionRuntimeReleasePending != 0) {
        dispatch->missionRuntimeReleasePending = 0;
        WindowsMissionRuntimeDestroy(dispatch->missionRuntime);
        dispatch->missionRuntime = NULL;
    }
    SyncHailstormCountdown(dispatch);
    SmackerWindowVideoState *const video = dispatch->transition.video;
    const uint8_t previousWindow = dispatch->refresh.currentWindowId;
    const int32_t previousVideoTarget = video->returnWindowId;
    if(video->playbackActive==0&&dispatch->host->videoTransitionActive==0){
        if(WindowsGameInputUpdate(&dispatch->gameInput,dispatch->host)!=
            MouseUpdateComplete){
            RaiseException(EXCEPTION_INT_DIVIDE_BY_ZERO,0,0,NULL);
            return;
        }
        dispatch->input.mouseX=dispatch->gameInput.mouse.logicalX;
        dispatch->input.mouseY=dispatch->gameInput.mouse.logicalY;
        /* Diagnostic-only: the scripted mouse writes the native cells, never
           Win32 messages, so the dispatch's own press latches would never move
           and the startup windows (0x0d among them) could not be driven. Take
           the same edges from the native cells the script does write. */
        if(WindowsGameInputDiagnosticMouseActive()!=0) {
            const MouseUpdateState *const m=&dispatch->gameInput.mouse;
            if(m->leftButtonPressed!=0) {
                dispatch->leftPressActive=1;
                dispatch->leftPressWindow=dispatch->refresh.currentWindowId;
                dispatch->leftPressedThisFrame=1;
            }
            if(m->rightButtonPressed!=0) {
                dispatch->rightPressActive=1;
                dispatch->rightPressWindow=dispatch->refresh.currentWindowId;
            }
            if(m->leftButtonReleased!=0) {
                if(dispatch->leftPressActive!=0) dispatch->input.mouseLeftWentUp=1;
                dispatch->leftPressActive=0;
            }
            if(m->rightButtonReleased!=0) {
                if(dispatch->rightPressActive!=0) dispatch->input.mouseRightWentUp=1;
                dispatch->rightPressActive=0;
            }
        }
    }
    /* The display-mode confirmation opened by F8/F9 or the Options rows,
       in or out of a mission. */
    if (dispatch->refresh.currentWindowId == WindowDisplayConfirm) {
        WindowsDisplayModeConfirmationFrame(dispatch->host,
            dispatch->input.mouseX, dispatch->input.mouseY,
            (uint8_t)(dispatch->leftPressedThisFrame != 0 &&
                dispatch->leftPressWindow == WindowDisplayConfirm),
            dispatch->gameInput.mouse.rightButtonPressed);
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId >= WindowEndPicture1 &&
        dispatch->refresh.currentWindowId <= WindowEndNotice) {
        EndPictureFrame(dispatch);
        return;
    }
    /* Windows 3 (menu dropdown), 6 (build panel), 8 (overlay menu), 7 (advisors), 0x11 (message
       list), 0x2A (labor priority) and 0x55 (cheat prompt) run the same mission frame so their own
       branches receive input. The unit command windows 0x1E, 0x1F, 0x20 and 0x49 draw the city
       0x0051E990 like window 1 (0x004D71C0) and take their input in 0x004D8310's command
       branches, which the mission frame runs for them. */
    if ((dispatch->refresh.currentWindowId == WindowCity ||
        dispatch->refresh.currentWindowId == WindowLegionCommand ||
        dispatch->refresh.currentWindowId == WindowTransportCommand ||
        dispatch->refresh.currentWindowId == WindowWarshipCommand ||
        dispatch->refresh.currentWindowId == WindowFortLegionCommand ||
        dispatch->refresh.currentWindowId == WindowCheatInput ||
        dispatch->refresh.currentWindowId == WindowCitySidebarSlide ||
        dispatch->refresh.currentWindowId == WindowCityTopMenu ||
        dispatch->refresh.currentWindowId == WindowCityBuildMenu ||
        dispatch->refresh.currentWindowId == WindowCityOverlayMenu ||
        dispatch->refresh.currentWindowId == WindowAdvisors ||
        dispatch->refresh.currentWindowId == WindowBuildingInfo ||
        dispatch->refresh.currentWindowId == WindowMessageList ||
        WindowsCityUiOwnsOptionWindow(
            dispatch->refresh.currentWindowId) ||
        (dispatch->host->editorFlag605a3c != 0 &&
            WindowsCityUiOwnsEditorWindow(dispatch->refresh.currentWindowId)) ||
        WindowsAdvisorsOwnsWindow(dispatch->refresh.currentWindowId)) &&
        dispatch->missionRuntime != NULL) {
        /* The File rows reach the saved-game dialog through this host; the
           city UI exists only once the first game frame has run. */
        WindowsCityUiBindFileDialogHook(dispatch->host,
            OpenFileDialogHook, dispatch);
        WindowsCityUiBindReplayHook(dispatch->host,
            MissionReplayHook, dispatch);
        BindRestartHooks(dispatch);
        if(WindowsMissionRuntimeGameFrame(dispatch->missionRuntime,
            dispatch->input.mouseX,dispatch->input.mouseY,
            dispatch->gameInput.mouse.leftButtonPressed,dispatch->gameInput.mouse.rightButtonPressed)!=0) {
            SyncHailstormCountdown(dispatch);
            GraphicsRefreshScreen(&dispatch->refresh,
                &dispatch->refreshOperations,0);
        }
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        return;
    }
    /* Window-zero drawing and hover; the full menu action chain remains a
       separate owner and is not replaced with invented campaign behavior. */
    /* Window 4 (0x0041AA60): wait for the deadline or a right release, then
       open the stored window; nothing is drawn meanwhile. */
    if (dispatch->refresh.currentWindowId == WindowTimedTransition) IntermezzoFrame(dispatch);
    if (dispatch->refresh.currentWindowId == WindowTimedTransition && dispatch->missionRuntime != NULL) {
        WindowsTimedWindowFrame(&dispatch->refresh.currentWindowId,
            &dispatch->host->graphics.redrawRequested,
            dispatch->gameInput.mouse.rightButtonReleased);
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    /* Window 0x34, the mission choice after a won mission or the briefing's
       back button, with the mission runtime that holds its button tables. */
    if (dispatch->refresh.currentWindowId == WindowMissionChoice &&
        dispatch->missionRuntime != NULL) {
        BindCampaignHooks(dispatch);
        WindowsMissionRuntimeMissionChoice(dispatch->missionRuntime,
            dispatch->input.mouseX, dispatch->input.mouseY,
            dispatch->leftPressWindow == WindowMissionChoice ?
                dispatch->leftPressedThisFrame : 0,
            dispatch->input.mouseLeftWentUp, dispatch->leftPressActive);
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    /* The ankh's mission review 0x3B shares the briefing owner. */
    if (dispatch->refresh.currentWindowId == WindowMissionBriefingAlt &&
        dispatch->missionRuntime != NULL) {
        WindowsMissionRuntimeBriefing(dispatch->missionRuntime,
            dispatch->input.mouseX, dispatch->input.mouseY,
            dispatch->leftPressWindow == WindowMissionBriefingAlt ?
                dispatch->leftPressedThisFrame : 0,
            dispatch->mouseButtonState == 0xf3, dispatch->leftPressActive);
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        GraphicsRefreshScreen(&dispatch->refresh, &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowMissionBriefing) {
        if (dispatch->missionRuntime == NULL) {
            static int32_t createReported;
            dispatch->missionRuntime = WindowsMissionRuntimeCreate(
                dispatch->host, &dispatch->briefing,
                &dispatch->refresh.currentWindowId);
            if (createReported == 0) {
                createReported = 1;
                WindowsDiagnosticLog(dispatch->missionRuntime != NULL ?
                    "LostTomb: briefing runtime created\n" :
                    "LostTomb: briefing runtime create failed\n");
            }
        }
        if (dispatch->missionRuntime != NULL) {
            /* The File rows reach the saved-game dialog through this host. */
            WindowsCityUiBindFileDialogHook(dispatch->host,
                OpenFileDialogHook, dispatch);
            WindowsCityUiBindReplayHook(dispatch->host,
                MissionReplayHook, dispatch);
            BindRestartHooks(dispatch);
            WindowsMissionRuntimeBriefing(dispatch->missionRuntime,
                dispatch->input.mouseX, dispatch->input.mouseY,
                dispatch->leftPressWindow == WindowMissionBriefing ? dispatch->leftPressedThisFrame : 0,
                dispatch->mouseButtonState == 0xf3,
                dispatch->leftPressActive);
        }
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        if (dispatch->refresh.currentWindowId == WindowMissionBriefing) {
            GraphicsRefreshScreen(&dispatch->refresh,
                &dispatch->refreshOperations, 0);
        }
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowFrontMenu) {
        WindowsSoundMenuMusic(&dispatch->host->sound,
            dispatch->host->settings.soundMusicEnabled,
            dispatch->host->settings.soundMusicVolume);
        GenericButtonFocusState focus = { 0 };
        const int32_t focused = GenericRectsGetFocus(
            (dispatch->host->graphics.renderWidth - 640) / 2,
            (dispatch->host->graphics.renderHeight - 480) / 2,
            frontMenuRects, MenuButtonCount,
            dispatch->input.mouseX, dispatch->input.mouseY, &focus);
        if (focused != dispatch->menuFocusedButton ||
            dispatch->host->graphics.redrawRequested != 0) {
            WindowsStartupHostDrawBootBackground(dispatch->host, WindowFrontMenu);
            WindowsStartupHostDrawBootForeground(dispatch->host, focused);
            dispatch->menuFocusedButton = focused;
        }
        if (focused > 0 && dispatch->leftPressedThisFrame != 0 &&
                dispatch->leftPressWindow == WindowFrontMenu) {
            DispatchFrontMenuAction(dispatch, focused - 1);
        }
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowPopup) {
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        int32_t focused = 0;
        int32_t accepted = 0;

        if (dispatch->input.mouseX >= originX + 336 &&
            dispatch->input.mouseX < originX + 370 &&
            dispatch->input.mouseY >= originY + 180 &&
            dispatch->input.mouseY < originY + 214) {
            focused = 1;
        } else if (dispatch->familyMessageButtonCount == 2 &&
            dispatch->input.mouseX >= originX + 272 &&
            dispatch->input.mouseX < originX + 306 &&
            dispatch->input.mouseY >= originY + 180 &&
            dispatch->input.mouseY < originY + 214) {
            focused = 2;
        }
        WindowsStartupHostDrawFamilyMessage(dispatch->host,
            dispatch->familyMessageTextEntry,
            dispatch->familyMessageButtonCount, focused);
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowPopup && focused != 0) {
            const uint8_t action = dispatch->familyMessageAction;
            accepted = focused == 1;
            dispatch->refresh.currentWindowId =
                dispatch->familyMessagePreviousWindow;
            dispatch->host->currentWindowId =
                dispatch->familyMessagePreviousWindow;
            if (action == FamilyMessageDelete) {
                if (accepted != 0) DeleteSelectedFamily(dispatch);
                else ReloadFamilyRegistry(dispatch,
                    dispatch->familyMessagePreviousProfile);
            } else if (action == FamilyMessageDuplicate) {
                BeginNewFamily(dispatch);
            }
            dispatch->host->graphics.redrawRequested = 1;
        }
        dispatch->familyMessageFocusedButton = (uint8_t)focused;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowMainMenu) {
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        GenericButtonFocusState focusState = { 0 };
        if (dispatch->input.mouseRightWentUp != 0 &&
            dispatch->rightPressWindow == WindowMainMenu) {
            FrontMenuOpenPlayerSelection(dispatch);
            dispatch->input.mouseRightWentUp = 0;
            dispatch->input.videoInputFlagB = 0;
            dispatch->host->graphics.redrawRequested = 1;
            return;
        }
        const int32_t focused = GenericRectsGetFocus(
            originX, originY, gameMenuRects,
            MenuButtonCount, dispatch->input.mouseX,
            dispatch->input.mouseY, &focusState);
        if (focused != dispatch->mainMenuFocusedButton ||
            dispatch->host->graphics.redrawRequested != 0) {
            WindowsStartupHostDrawMainMenu(dispatch->host,
                &dispatch->mainMenuWindow,
                dispatch->playerSelection.playerName, focused);
            dispatch->mainMenuFocusedButton = focused;
        }
        if (focused > 0 && dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMainMenu) {
            DispatchMainMenuAction(dispatch, focused - 1);
        }
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        if (dispatch->refresh.currentWindowId == WindowMainMenu) {
            GraphicsRefreshScreen(&dispatch->refresh,
                &dispatch->refreshOperations, 0);
            return;
        }
    }
    if (dispatch->refresh.currentWindowId == WindowFileDialog) {
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        GenericButtonFocusState focusState = { 0 };
        const int32_t focused = GenericRectsGetFocus(
            originX, originY, savedGameRowRects, 12,
            dispatch->input.mouseX, dispatch->input.mouseY, &focusState);

        int32_t buttonsHandled = 0;

        /* 0x00532340 is the window's foreground, drawn every frame like the
           native one, which also blinks the caret 0x00537140; 0x007056C8 is
           the hovered row it highlights. */
        dispatch->fileDialogFocus7056c8 = focused;
        WindowsStartupHostDrawSavedGameList(dispatch->host,
            &dispatch->savedGameFiles,
            dispatch->savedGameFirstVisible, focused,
            (int32_t)dispatch->fileDialogMode,
            &dispatch->savedGameErrorCountdown,
            (const char *)(const void *)dispatch->fileDialogName,
            dispatch->fileDialogButtons,
            (int32_t)dispatch->savedGameSlot6059ec);
        if (dispatch->input.mouseRightWentUp != 0 &&
            dispatch->rightPressWindow == WindowFileDialog) {
            dispatch->refresh.currentWindowId =
                (uint8_t)dispatch->menuLoadReturnWindow;
            dispatch->host->currentWindowId =
                dispatch->refresh.currentWindowId;
            dispatch->host->graphics.redrawRequested = 1;
        } else if (focused > 0 && dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowFileDialog) {
            /* The row callback 0x00402A80 copies the name into the field
               0x00E37100 and puts the caret at its end, which is what the
               OK 0x00402720 then reads. */
            dispatch->host->buttonParameter = focused - 1;
            LoadSaveSelectRow(&dispatch->loadSave);
            dispatch->host->graphics.redrawRequested = 1;
        } else {
            /* 0x00425990 over the table 0x005C79F0: hover, the pressed
               image and the callbacks 0x00402720 (cancel/accept) and
               0x00402980 (up/down). The trigger after the table is the first
               record of 0x005C7A80, 4. */
            ImageButtonInputState *const input =
                &dispatch->fileDialogButtonInput;
            input->cursorX = dispatch->input.mouseX;
            input->cursorY = dispatch->input.mouseY;
            input->leftPressed = (uint8_t)(dispatch->leftPressedThisFrame != 0 &&
                dispatch->leftPressWindow == WindowFileDialog);
            input->rightPressed = 0;
            input->leftDown = (uint8_t)(dispatch->leftPressActive != 0);
            input->userData = dispatch;
            input->dispatch = FileDialogButtonAction;
            buttonsHandled = ImageButtonsHandleMouse(originX,
                originY, dispatch->fileDialogButtons, 4, 4, input);
            if (input->redrawRequested != 0) {
                input->redrawRequested = 0;
                dispatch->host->graphics.redrawRequested = 1;
            }
        }
        /* 0x004D8310 also confirms when the name field reports Return on the
           shared 0x00E20998 cell, with the parameter forced to 1. */
        if (*dispatch->host->textInput.returnPressed != 0) {
            *dispatch->host->textInput.returnPressed = 0;
            HostFileDialogConfirm(dispatch, 1);
        }
        if (buttonsHandled == 0 &&
            dispatch->leftPressWindow == WindowFileDialog &&
            LoadDialogDragScrollbar(
                dispatch->leftPressActive, dispatch->input.mouseX,
                dispatch->input.mouseY, originX, originY,
                dispatch->savedGameFiles.count,
                &dispatch->savedGameFirstVisible) != 0) {
            dispatch->host->graphics.redrawRequested = 1;
        }
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        if (dispatch->refresh.currentWindowId == WindowFileDialog) {
            GraphicsRefreshScreen(&dispatch->refresh,
                &dispatch->refreshOperations, 0);
            return;
        }
    }
    if (dispatch->refresh.currentWindowId == WindowMapFileDialog &&
        MapDialogName(dispatch) != NULL) {
        /* 0x004D8310 window 16: field 4 0x004CC500 each frame, Return as the
           OK 0x004099B0 with parameter 1, a right press back to the city,
           the rows 0x005C3118 (0x00402A80), the image buttons 0x005C7A80
           and otherwise the list slider 0x004029D0. */
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        GenericButtonFocusState focusState = { 0 };
        TextInputState *const text = &dispatch->host->textInput;
        int32_t buttonsHandled = 0;
        int32_t focused;

        TextInputActivate(text, StartupTextFieldMapName);
        if (*text->returnPressed != 0) {
            *text->returnPressed = 0;
            MapDialogAccept(dispatch, 1);
        }
        focused = GenericRectsGetFocus(originX, originY,
            savedGameRowRects, 12, dispatch->input.mouseX,
            dispatch->input.mouseY, &focusState);
        dispatch->fileDialogFocus7056c8 = focused;
        if (dispatch->refresh.currentWindowId != WindowMapFileDialog) {
            /* The OK closed the dialog. */
        } else if (dispatch->gameInput.mouse.rightButtonPressed != 0) {
            dispatch->refresh.currentWindowId = WindowCity;
            dispatch->host->graphics.redrawRequested = 1;
        } else if (focused > 0 && dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapFileDialog) {
            dispatch->host->buttonParameter = focused - 1;
            LoadSaveSelectRow(&dispatch->loadSave);
            dispatch->host->graphics.redrawRequested = 1;
        } else {
            ImageButtonInputState *const input =
                &dispatch->fileDialogButtonInput;
            input->cursorX = dispatch->input.mouseX;
            input->cursorY = dispatch->input.mouseY;
            input->leftPressed = (uint8_t)(dispatch->leftPressedThisFrame != 0 &&
                dispatch->leftPressWindow == WindowMapFileDialog);
            input->rightPressed = 0;
            input->leftDown = (uint8_t)(dispatch->leftPressActive != 0);
            input->userData = dispatch;
            input->dispatch = MapDialogButtonAction;
            buttonsHandled = ImageButtonsHandleMouse(originX,
                originY, dispatch->mapDialogButtons, 4, 4, input);
            if (input->redrawRequested != 0) {
                input->redrawRequested = 0;
                dispatch->host->graphics.redrawRequested = 1;
            }
            if (buttonsHandled == 0 &&
                dispatch->leftPressWindow == WindowMapFileDialog &&
                LoadDialogDragScrollbar(
                    dispatch->leftPressActive, dispatch->input.mouseX,
                    dispatch->input.mouseY, originX, originY,
                    dispatch->savedGameFiles.count,
                    &dispatch->savedGameFirstVisible) != 0) {
                dispatch->host->graphics.redrawRequested = 1;
            }
        }
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        if (dispatch->refresh.currentWindowId == WindowMapFileDialog) {
            /* 0x005325F0 over the frozen city frame. */
            WindowsStartupHostDrawMapFileList(dispatch->host,
                &dispatch->savedGameFiles,
                dispatch->savedGameFirstVisible, focused,
                (int32_t)dispatch->fileDialogMode,
                &dispatch->savedGameErrorCountdown,
                MapDialogName(dispatch), dispatch->mapDialogButtons,
                (int32_t)dispatch->savedGameSlot6059ec);
            GraphicsRefreshScreen(&dispatch->refresh,
                &dispatch->refreshOperations, 0);
            return;
        }
    }
    if (dispatch->refresh.currentWindowId == WindowNameInput) {
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        const int32_t listButtonFocused =
            dispatch->input.mouseX >= originX + 352 &&
            dispatch->input.mouseX < originX + 377 &&
            dispatch->input.mouseY >= originY + 246 &&
            dispatch->input.mouseY < originY + 271;
        const int32_t acceptButtonFocused =
            dispatch->input.mouseX >= originX + 464 &&
            dispatch->input.mouseX < originX + 498 &&
            dispatch->input.mouseY >= originY + 249 &&
            dispatch->input.mouseY < originY + 283;
        const int32_t focusedButton = listButtonFocused != 0 ? 1 :
            acceptButtonFocused != 0 ? 2 : 0;

        if (dispatch->input.mouseRightWentUp != 0 &&
            dispatch->rightPressWindow == WindowNameInput) {
            FrontMenuOpenPlayerSelection(dispatch);
        } else if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowNameInput) {
            if (listButtonFocused != 0) {
                PlayerNameChoicesOpen(
                    &dispatch->refresh.currentWindowId,
                    &dispatch->host->graphics.redrawRequested);
                dispatch->host->currentWindowId =
                    dispatch->refresh.currentWindowId;
            } else if (acceptButtonFocused != 0) {
                AcceptNewFamily(dispatch);
            }
        }

        if (dispatch->refresh.currentWindowId != WindowNameInput) {
            dispatch->leftPressedThisFrame = 0;
            dispatch->input.mouseLeftWentUp = 0;
            dispatch->input.mouseRightWentUp = 0;
            return;
        }

        /* Native foreground 0x00520B90 runs each frame so 0x00537140 can
           animate the edit caret. */
        WindowsStartupHostDrawPlayerNameInput(
            dispatch->host, &dispatch->playerSelection,
            focusedButton);
        dispatch->playerSelectionFocusedButton = focusedButton;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowCampaignMenu) {
        static const int16_t periodButtons[9][4] = {
            { 20, 291, 164, 316 }, { 20, 321, 164, 346 },
            { 172, 261, 316, 286 }, { 172, 291, 316, 316 },
            { 172, 321, 316, 346 }, { 20, 391, 164, 416 },
            { 20, 421, 164, 446 }, { 172, 391, 316, 416 },
            { 172, 421, 316, 446 }
        };
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        const int32_t selected = (int32_t)dispatch->menuField7027ac;
        const int32_t latest = (int32_t)dispatch->menuField7027b0;
        const int32_t mode = (int32_t)dispatch->menuCampaignMode6fdc98;
        const int32_t imageButtonCount =
            CampaignMenuImageButtonCount(
                (uint32_t)mode, (uint32_t)selected, (uint32_t)latest);
        const int32_t selectedEnabled =
            CampaignMenuPeriodValid(selected) &&
            imageButtonCount != 0;
        int32_t focused = 0;

        for (int32_t index = 0; index < 9; ++index) {
            if (dispatch->input.mouseX >= originX + periodButtons[index][0] &&
                dispatch->input.mouseX < originX + periodButtons[index][2] &&
                dispatch->input.mouseY >= originY + periodButtons[index][1] &&
                dispatch->input.mouseY < originY + periodButtons[index][3]) {
                focused = index + 1;
                break;
            }
        }
        if (mode == 1 &&
            dispatch->input.mouseX >= originX + 32 &&
            dispatch->input.mouseX < originX + 192 &&
            dispatch->input.mouseY >= originY + 208 &&
            dispatch->input.mouseY < originY + 233) {
            focused = 10;
        } else if (mode == 1 &&
            dispatch->input.mouseX >= originX + 195 &&
            dispatch->input.mouseX < originX + 288 &&
            dispatch->input.mouseY >= originY + 208 &&
            dispatch->input.mouseY < originY + 233) {
            focused = 11;
        } else if (selectedEnabled &&
            dispatch->input.mouseX >= originX + 600 &&
            dispatch->input.mouseX < originX + 627 &&
            dispatch->input.mouseY >= originY + 440 &&
            dispatch->input.mouseY < originY + 467) {
            focused = 12;
        } else if (selectedEnabled && mode == 1 &&
            dispatch->input.mouseX >= originX + 335 &&
            dispatch->input.mouseX < originX + 362 &&
            dispatch->input.mouseY >= originY + 440 &&
            dispatch->input.mouseY < originY + 467) {
            focused = 13;
        }
        if (focused != dispatch->campaignMenuFocusedButton) {
            dispatch->campaignMenuFocusedButton = focused;
            dispatch->host->graphics.redrawRequested = 1;
        }
        if (dispatch->input.mouseRightWentUp != 0 &&
            dispatch->rightPressWindow == WindowCampaignMenu &&
            (mode == 1 || latest == 0)) {
            OpenSelectedPlayerMenu(dispatch);
            dispatch->host->graphics.redrawRequested = 1;
        } else if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowCampaignMenu) {
            if (focused >= 1 && focused <= 9) {
                CampaignMenuState state =
                    HostCampaignMenuState(dispatch);
                CampaignMenuSelectPeriod(&state,
                    (uint32_t)(focused - 1));
            } else if (focused == 10 && mode == 1) {
                CampaignMenuState state =
                    HostCampaignMenuState(dispatch);
                const CampaignMenuOperations operations = {
                    dispatch, MainMenuOpenMapSelection,
                    CampaignMenuPlayVideo,
                    CampaignMenuStartCampaign,
                    CampaignMenuBeginBriefing
                };
                (void)CampaignMenuOpenIndividualMissions(
                    &state, &operations);
            } else if (focused == 12 && selectedEnabled) {
                CampaignMenuState state =
                    HostCampaignMenuState(dispatch);
                const CampaignMenuOperations operations = {
                    dispatch, MainMenuOpenMapSelection,
                    CampaignMenuPlayVideo,
                    CampaignMenuStartCampaign,
                    CampaignMenuBeginBriefing
                };
                CampaignMenuStartSelected(&state, &operations);
            } else if (focused == 13 && mode == 1) {
                HostMapSelectionBack(dispatch);
            }
        }
        if (dispatch->refresh.currentWindowId == WindowCampaignMenu &&
            dispatch->host->graphics.redrawRequested != 0) {
            WindowsStartupHostDrawCampaignMenu(dispatch->host,
                dispatch->playerSelection.playerName,
                (int32_t)dispatch->menuField7027ac,
                (int32_t)dispatch->menuField7027b0,
                (int32_t)dispatch->menuCampaignMode6fdc98,
                dispatch->campaignMenuFocusedButton);
        }
        dispatch->host->currentWindowId =
            dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowNameList) {
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        const int32_t panelX = originX + 110;
        const int32_t panelY = originY + 30;
        int32_t focused = 0;

        for (int32_t index = 0; index < 42 && focused == 0; ++index) {
            const int32_t column = index >= 21;
            const int32_t row = index - column * 21;
            const int32_t left = panelX + (column != 0 ? 230 : 5);
            const int32_t top = panelY + 14 + row * 20;
            if (dispatch->input.mouseX >= left &&
                dispatch->input.mouseX < left + 96 &&
                dispatch->input.mouseY >= top &&
                dispatch->input.mouseY < top + 18) {
                focused = index + 1;
            }
        }
        if (focused == 0 && dispatch->input.mouseX >= panelX + 325 &&
            dispatch->input.mouseX < panelX + 400 &&
            dispatch->input.mouseY >= panelY + 414 &&
            dispatch->input.mouseY < panelY + 432) {
            focused = 43;
        }
        if (dispatch->input.mouseRightWentUp != 0 &&
            dispatch->rightPressWindow == WindowNameList) {
            PlayerNameChoicesClose(
                &dispatch->frontMenuActionReset,
                &dispatch->refresh.currentWindowId,
                &dispatch->host->graphics.redrawRequested);
            dispatch->host->currentWindowId =
                dispatch->refresh.currentWindowId;
        } else if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowNameList) {
            if (focused == 43) {
                PlayerNameChoicesClose(
                    &dispatch->frontMenuActionReset,
                    &dispatch->refresh.currentWindowId,
                    &dispatch->host->graphics.redrawRequested);
                dispatch->host->currentWindowId =
                    dispatch->refresh.currentWindowId;
            } else if (focused >= 1 && focused <= 42 &&
                focused != 1 && focused != 22) {
                const int32_t choice = focused - 1;
                const char *name;
                TextSelect(&dispatch->host->textSelection,
                    197, choice);
                name = dispatch->host->textSelection.current;
                if (name != NULL) {
                    (void)strncpy_s(
                        dispatch->playerSelection.playerName,
                        PlayerNameCapacity,
                        name, _TRUNCATE);
                    dispatch->playerSelection.selectedNameChoice = choice;
                    dispatch->host->graphics.redrawRequested = 1;
                }
            }
        }
        if (dispatch->refresh.currentWindowId == WindowNameList) {
            WindowsStartupHostDrawPlayerNameChoices(
                dispatch->host, &dispatch->playerSelection, focused);
            GraphicsRefreshScreen(&dispatch->refresh,
                &dispatch->refreshOperations, 0);
        }
        dispatch->playerSelectionFocusedButton = focused;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowPlayerSelection) {
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        GenericButtonFocusState focusState = { 0 };
        const int32_t focused = GenericRectsGetFocus(
            originX, originY, playerSelectionRects, 16,
            dispatch->input.mouseX, dispatch->input.mouseY, &focusState);
        if (dispatch->input.mouseRightWentUp != 0 &&
            dispatch->rightPressWindow == WindowPlayerSelection) {
            dispatch->refresh.currentWindowId = WindowFrontMenu;
            dispatch->host->currentWindowId = WindowFrontMenu;
            dispatch->host->graphics.redrawRequested = 1;
            dispatch->menuFocusedButton = 0;
        }
        if (focused != dispatch->playerSelectionFocusedButton ||
            dispatch->host->graphics.redrawRequested != 0) {
            WindowsStartupHostDrawPlayerSelection(
                dispatch->host, &dispatch->playerSelection, focused);
            dispatch->playerSelectionFocusedButton = focused;
        }
        if (dispatch->leftPressActive != 0 &&
            dispatch->leftPressWindow == WindowPlayerSelection &&
            dispatch->input.mouseX >= originX + 0x1d0 &&
            dispatch->input.mouseX <= originX + 0x1f0 &&
            dispatch->input.mouseY >= originY + 0x91 &&
            dispatch->input.mouseY <= originY + 300 &&
            PlayerSelectionDragScrollbar(
                &dispatch->playerSelection, dispatch->input.mouseY,
                originY) != 0) {
            dispatch->host->graphics.redrawRequested = 1;
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowPlayerSelection) {
            if (dispatch->input.mouseX >= originX + 464 &&
                dispatch->input.mouseX < originX + 498 &&
                dispatch->input.mouseY >= originY + 120 &&
                dispatch->input.mouseY < originY + 154) {
                WindowsStartupDispatchScrollPlayerList(dispatch, 0);
            } else if (dispatch->input.mouseX >= originX + 464 &&
                dispatch->input.mouseX < originX + 498 &&
                dispatch->input.mouseY >= originY + 300 &&
                dispatch->input.mouseY < originY + 334) {
                WindowsStartupDispatchScrollPlayerList(dispatch, 1);
            } else if (focused >= 1 && focused <= 12) {
                LoadClickedPlayerProfile(dispatch, focused - 1);
            } else if (focused == 13) {
                BeginNewFamily(dispatch);
            } else if (focused == 14) {
                ShowFamilyMessage(dispatch, 0x5a, 2,
                    FamilyMessageDelete);
            } else if (focused == 15) {
                PlayerProfileActions actions;

                /* Native 0x00516990, through its C translation. */
                PlayerProfileActionsBind(dispatch, &actions);
                PlayerProfileOpenMenu(&actions);
            } else if (focused == 16) {
                /* Native 0x00402BB0 returns to window zero. */
                dispatch->refresh.currentWindowId = WindowFrontMenu;
                dispatch->host->currentWindowId = WindowFrontMenu;
                dispatch->host->graphics.redrawRequested = 1;
                dispatch->menuFocusedButton = 0;
            }
        }
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowMapSelection) {
        const int32_t originX =
            (dispatch->host->graphics.renderWidth - 640) / 2;
        const int32_t originY =
            (dispatch->host->graphics.renderHeight - 480) / 2;
        const int32_t listTop = originY +
            (dispatch->customMapSelection.visibleRows == 13 ? 252 : 220);
        int32_t focusedButton = 0;
        int32_t hoveredRow = -1;
        const int32_t upY = originY +
            (dispatch->customMapSelection.visibleRows == 13 ? 247 : 215);
        const int32_t difficultyVisible =
            MapSelectionDifficultyButtonsVisible(
                *dispatch->menuSelectionFlag605a3c,
                dispatch->customMapSelection.mapList,
                dispatch->menuMapMode704dac);
        if (dispatch->input.mouseX >= originX + 24 &&
            dispatch->input.mouseX < originX + 280 &&
            dispatch->input.mouseY >= listTop &&
            dispatch->input.mouseY < listTop +
                dispatch->customMapSelection.visibleRows * 16) {
            hoveredRow = (dispatch->input.mouseY - listTop) / 16;
            if (dispatch->customMapSelection.firstVisibleFile +
                    hoveredRow >= dispatch->customMapFiles.count) {
                hoveredRow = -1;
            }
        }
        if (dispatch->input.mouseX >= originX + 282 &&
            dispatch->input.mouseX < originX + 316 &&
            dispatch->input.mouseY >= upY &&
            dispatch->input.mouseY < upY + 34) focusedButton = 1;
        else if (dispatch->input.mouseX >= originX + 282 &&
            dispatch->input.mouseX < originX + 316 &&
            dispatch->input.mouseY >= originY + 435 &&
            dispatch->input.mouseY < originY + 469) focusedButton = 2;
        else if (dispatch->input.mouseX >= originX + 335 &&
            dispatch->input.mouseX < originX + 362 &&
            dispatch->input.mouseY >= originY + 440 &&
            dispatch->input.mouseY < originY + 467) focusedButton = 3;
        else if (MapSelectionImageButtonCount(
                &dispatch->customMapSelection) == 4 &&
            dispatch->input.mouseX >= originX + 600 &&
            dispatch->input.mouseX < originX + 627 &&
            dispatch->input.mouseY >= originY + 440 &&
            dispatch->input.mouseY < originY + 467) focusedButton = 4;
        else if (difficultyVisible != 0 &&
            dispatch->input.mouseY >= originY + 392 &&
            dispatch->input.mouseY < originY + 409 &&
            dispatch->input.mouseX >= originX + 368 &&
            dispatch->input.mouseX < originX + 385) focusedButton = 5;
        else if (difficultyVisible != 0 &&
            dispatch->input.mouseY >= originY + 392 &&
            dispatch->input.mouseY < originY + 409 &&
            dispatch->input.mouseX >= originX + 385 &&
            dispatch->input.mouseX < originX + 402) focusedButton = 6;
        else if (dispatch->customMapSelection.mapList == MapSelectionListCampaignMissions &&
            dispatch->input.mouseX >= originX + 350 &&
            dispatch->input.mouseX < originX + 600 &&
            dispatch->input.mouseY >= originY + 410 &&
            dispatch->input.mouseY < originY + 433) focusedButton = 9;
        else if (dispatch->customMapSelection.mapList == MapSelectionListCampaignMissions &&
            dispatch->input.mouseX >= originX + 32 &&
            dispatch->input.mouseX < originX + 192 &&
            dispatch->input.mouseY >= originY + 208 &&
            dispatch->input.mouseY < originY + 233) focusedButton = 7;
        else if (dispatch->customMapSelection.mapList == MapSelectionListCampaignMissions &&
            dispatch->input.mouseX >= originX + 195 &&
            dispatch->input.mouseX < originX + 288 &&
            dispatch->input.mouseY >= originY + 208 &&
            dispatch->input.mouseY < originY + 233) focusedButton = 8;
        if (focusedButton != dispatch->mapSelectionFocusedButton ||
            hoveredRow != dispatch->mapSelectionHoveredRow) {
            dispatch->mapSelectionFocusedButton = focusedButton;
            dispatch->mapSelectionHoveredRow = hoveredRow;
            dispatch->host->graphics.redrawRequested = 1;
        }
        if (dispatch->input.mouseRightWentUp != 0 &&
            dispatch->rightPressWindow == WindowMapSelection) {
            HostMapSelectionBack(dispatch);
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            dispatch->input.mouseX >= originX + 24 &&
            dispatch->input.mouseX < originX + 280 &&
            dispatch->input.mouseY >= listTop &&
            dispatch->input.mouseY < listTop +
                dispatch->customMapSelection.visibleRows * 16) {
            /* A successful row selection requests the redraw itself. */
            MapSelectionActivateRow(dispatch,
                (dispatch->input.mouseY - listTop) / 16);
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            dispatch->input.mouseX >= originX + 282 &&
            dispatch->input.mouseX < originX + 316) {
            if (dispatch->input.mouseY >= upY &&
                dispatch->input.mouseY < upY + 34) {
                WindowsStartupDispatchScrollMapList(dispatch, 0);
            } else if (dispatch->input.mouseY >= originY + 435 &&
                dispatch->input.mouseY < originY + 469) {
                WindowsStartupDispatchScrollMapList(dispatch, 1);
            }
        }
        if (dispatch->leftPressActive != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            CustomMapSelectionDragScrollbar(
                &dispatch->customMapSelection, dispatch->input.mouseX,
                dispatch->input.mouseY, originX, originY) != 0) {
            dispatch->host->graphics.redrawRequested = 1;
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            (focusedButton == 5 || focusedButton == 6)) {
            MapSelectionAdjustDifficultyUi(dispatch,
                focusedButton == 5);
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            dispatch->customMapSelection.mapList == MapSelectionListCampaignMissions &&
            dispatch->input.mouseX >= originX + 350 &&
            dispatch->input.mouseX < originX + 600 &&
            dispatch->input.mouseY >= originY + 410 &&
            dispatch->input.mouseY < originY + 433) {
            MapSelectionToggleMode(
                &dispatch->menuMapMode704dac,
                &dispatch->host->graphics.redrawRequested);
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            focusedButton == 4) {
            HostMapSelectionStart(dispatch);
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            focusedButton == 8) {
            CampaignMenuState state = HostCampaignMenuState(dispatch);
            (void)CampaignMenuOpenCampaigns(&state);
            dispatch->host->currentWindowId = WindowCampaignMenu;
            dispatch->campaignMenuFocusedButton = 0;
        }
        if (dispatch->leftPressedThisFrame != 0 &&
            dispatch->leftPressWindow == WindowMapSelection &&
            dispatch->input.mouseX >= originX + 335 &&
            dispatch->input.mouseX < originX + 362 &&
            dispatch->input.mouseY >= originY + 440 &&
            dispatch->input.mouseY < originY + 467) {
            HostMapSelectionBack(dispatch);
        }
        if (dispatch->refresh.currentWindowId == WindowMapSelection &&
            dispatch->host->graphics.redrawRequested != 0) {
            WindowsStartupHostDrawCustomMapList(dispatch->host,
                dispatch->playerSelection.playerName,
                &dispatch->customMapSelection,
                dispatch->customMapSelection.mapList == MapSelectionListCampaignMissions,
                *dispatch->menuSelectionFlag605a3c,
                dispatch->menuMapMode704dac,
                dispatch->mapSelectionFocusedButton,
                dispatch->mapSelectionHoveredRow);
        }
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        /* This frame belongs to window 0x3d even when its callback changes
           the active window.  Native input dispatch returns after that
           callback; falling through would dispatch the new window a second
           time with transition-owned input state that is not bound here. */
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowHighScores) {
        const HighScoresInput input = {
            dispatch->input.mouseX,
            dispatch->input.mouseY,
            dispatch->leftPressedThisFrame,
            dispatch->leftPressActive,
            dispatch->input.mouseRightWentUp
        };
        if (dispatch->host->graphics.redrawRequested != 0) {
            HighScoresDrawBackground(&dispatch->highScores,
                &dispatch->highScoresOperations);
        }
        HighScoresDrawForeground(&dispatch->highScores,
            &dispatch->highScoresOperations);
        (void)HighScoresHandleInput(&dispatch->highScores, &input);
        dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
        dispatch->leftPressedThisFrame = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
        GraphicsRefreshScreen(&dispatch->refresh,
            &dispatch->refreshOperations, 0);
        return;
    }
    if (dispatch->refresh.currentWindowId == WindowLogoScreen &&
        dispatch->host->graphics.redrawRequested != 0) {
        WindowsSoundMenuMusic(&dispatch->host->sound,
            dispatch->host->settings.soundMusicEnabled,
            dispatch->host->settings.soundMusicVolume);
        WindowsStartupHostDrawBootBackground(dispatch->host, WindowLogoScreen);
        WindowsStartupHostDrawBootForeground(dispatch->host, 0);
    }
    /* Draw before input, as at 004D6C62/004D6C67. A natural end may select
       the next video, which the input dispatcher starts in this same frame. */
    if (dispatch->refresh.currentWindowId == WindowVideo) {
        (void)SmackerVideoDraw(video, &dispatch->movieDraw);
    }
    if (previousWindow != dispatch->refresh.currentWindowId) {
        /* A release collected for the movie must not advance the screen
           selected by its natural end in this same frame. */
        dispatch->leftPressActive = 0;
        dispatch->rightPressActive = 0;
        dispatch->input.mouseLeftWentUp = 0;
        dispatch->input.mouseRightWentUp = 0;
        dispatch->input.videoInputFlagA = 0;
        dispatch->input.videoInputFlagB = 0;
    }
    /* 0x00E38DB0/0x00E38DAC are live natively; a display mode change
       follows the bind. */
    dispatch->transition.screenWidth = dispatch->host->graphics.screenWidth;
    dispatch->transition.screenHeight = dispatch->host->graphics.screenHeight;
    {
        /* 0x00D3B180 belongs to the city's message dialog while a game is up. */
        const int32_t *const messageVideo =
            WindowsMissionRuntimeMessageVideo(dispatch->missionRuntime);
        dispatch->transition.videoDialogOverlayActive =
            messageVideo != NULL ? messageVideo : &dispatch->dialogActive;
    }
    StartupWindowTransitionDispatch(&dispatch->transition);
    dispatch->host->currentWindowId = dispatch->refresh.currentWindowId;
    if (previousWindow != dispatch->refresh.currentWindowId ||
        previousVideoTarget != video->returnWindowId) {
        dispatch->leftPressActive = 0;
        dispatch->rightPressActive = 0;
    }
    if (dispatch->refresh.currentWindowId == WindowFrontMenu) {
        WindowsStartupHostDrawBootBackground(dispatch->host, WindowFrontMenu);
        WindowsStartupHostDrawBootForeground(dispatch->host, 0);
    }
    dispatch->input.mouseLeftWentUp = 0;
    dispatch->input.mouseRightWentUp = 0;
    dispatch->input.videoInputFlagA = 0;
    dispatch->input.videoInputFlagB = 0;
    dispatch->leftPressedThisFrame = 0;
    GraphicsRefreshScreen(&dispatch->refresh,
        &dispatch->refreshOperations, 0);
}

void WindowsStartupDispatchDiagnosticOpenMapSelection(
    WindowsStartupDispatch *dispatch, int32_t campaignMode)
{
    /* The callers set 0x00704DB0 and 0x00704DAC (3 custom, 2 campaign). */
    dispatch->customMapSelection.mapList = campaignMode != 0;
    dispatch->menuMapMode704dac = campaignMode != 0 ?
        MapSelectionInfoPriorResults : MapSelectionInfoObjectives;
    HostMapSelectionShow(dispatch);
}

int32_t WindowsStartupDispatchDiagnosticBeginPeriod(WindowsStartupDispatch *d)
{
    d->refresh.currentWindowId=WindowCampaignMenu;d->host->currentWindowId=WindowCampaignMenu;
    d->menuField7027ac=0;d->menuField7027b0=0;d->menuCampaignMode6fdc98=0;
    WindowsStartupDispatchFrame(d); /* Real period menu before movie. */
    CampaignMenuState state=HostCampaignMenuState(d);
    const CampaignMenuOperations operations={d,MainMenuOpenMapSelection,
        CampaignMenuPlayVideo,CampaignMenuStartCampaign,CampaignMenuBeginBriefing};
    CampaignMenuStartSelected(&state,&operations);
    return 1;
}
