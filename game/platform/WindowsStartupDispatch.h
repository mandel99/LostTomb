#pragma once

#include "platform/WindowsStartupHost.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsSmacker.h"
#include "runtime/StartupWindowTransition.h"
#include "runtime/TextInputState.h"
#include "scenario/CampaignRecords.h"
#include "ui/HighScores.h"
#include "ui/MainMenuOpen.h"
#include "ui/MessageBox.h"
#include "ui/Briefing.h"
#include "ui/PlayerProfileActions.h"
#include "runtime/FileList.h"
#include "ui/LoadSaveActions.h"
#include "ui/ImageButtonInput.h"
#include "runtime/PlatformMeasureSpeed.h"

typedef struct WindowsStartupDispatch {
    WindowsStartupHost *host;
    WindowsSmacker smacker;
    SmackerMovieOpenOperations movieOpen;
    SmackerVideoDrawOperations movieDraw;
    SmackerSurfaceDescription movieLockDescription;
    SmackerWindowVideoStopOperations movieStop;
    SmackerWindowVideoState video;
    GraphicsRefreshState refresh;
    GraphicsRefreshOperations refreshOperations;
    PlatformMeasurementState platformMeasurement;
    PlatformMeasurementOperations platformMeasurementOperations;
    StartupWindowInputState input;
    WindowsGameInput gameInput;
    StartupWindowDispatcherEntryState entry;
    StartupWindowTransitionContext transition;
    TimedWindowTransitionContext timedTransition;
    HighScoresState highScores;
    HighScoreRecord highScoreRecords[HighScoreCapacity];
    HighScoresOperations highScoresOperations;
    MainMenuWindowState mainMenuWindow;
    MessageBoxState exitMessageBox;
    FileList playerProfileFiles;
    PlayerSelectionState playerSelection;
    char playerRecordPath[PlayerPathBytes];
    char playerDirectoryPath[PlayerPathBytes];
    int32_t playerClickedRow; /* 0x00D3B198 for the family rows */
    TextInputState playerNameTextInput;
    int32_t playerSelectionReturnWindow;
    char uiFeedbackCountdown;
    FileList savedGameFiles;
    int32_t savedGameFirstVisible, savedGameSelectedRow;
    uint8_t savedGameErrorCountdown;
    /* Native cells of the load/save/delete dialog (window 13), used by the
       File rows 0x00402450/0x00402540/0x00402630 through their own owners. */
    FileSelectorState fileSelector;
    LoadSaveActionsState loadSave;
    int32_t savedGameCount;                 /* 0x006059F8 */
    /* Window 13's image buttons 0x005C79F0 (cancel, accept, up, down) and
       the input cells 0x00425990 uses with them. */
    ImageButtonRecord fileDialogButtons[4];
    ImageButtonInputState fileDialogButtonInput;
    /* The editor's map file dialog (window 16) over the same list cells: its
       image buttons 0x005C7A80 (accept, cancel, up, down) and 0x00F53F2C,
       which 0x00409580 and 0x00409830 clear and no native code reads. */
    ImageButtonRecord mapDialogButtons[4];
    uint32_t mapDialogUnreadCell;
    uint32_t savedGameScrollMode;          /* 0x006059EC */
    uint32_t savedGameUnusedCell;          /* 0x00E36EFC */
    uint32_t fileDialogToolFallback;       /* stands in for 0x006059E8 out of game */
    uint8_t fileDialogMode;                 /* 0x00D3B1C0: 0 save, 1 load, 2 delete */
    char fileDialogDirectory[260];          /* 0x00EADEA4 */
    uint32_t fileDialogName[16];            /* 0x00E37100 */
    uint32_t fileDialogAlternateName[16];  /* 0x00E37078 */
    char fileDialogLastName[64];           /* 0x00E370BC */
    /* Window 13 OK 0x00402720. The focus cells it clears have no other host
       owner yet, except 0x007056B8, which the city tooltip owns while a game
       is up; 0x007027B4 lives on the loaded scene, so a dispatch cell stands
       in for it out of game. */
    int32_t fileDialogSecondaryFocus, fileDialogFocus;
    int32_t fileDialogImageFocus, fileDialogListFocus;
    char fileDialogReplayPath[260];        /* 0x00700998 */
    uint8_t fileDialogReplayFallback;      /* stands in for 0x007027B4 */
    char fileDialogRecordPath[260];        /* 0x00EADDA0 */
    uint8_t fileDialogSaveReported;
    const char *fileDialogSecondaryText; /* 0x00E20764 */
    /* 0x00704C00: the map list and the 100 DWORDs after it (0x00704C1C),
       where 0x0041DF70 stores the campaign's mission indexes. */
    FileList customMapFiles;
    int32_t customMapMissionIds[100];
    FileListIndexContext customMapFileIndex;
    CustomMapSelectionState customMapSelection;
    int32_t entryResults[4];
    int32_t mouseXUi, mouseYUi, inputMode, dialogActive;
    uint8_t leftPressActive, rightPressActive;
    uint8_t leftPressWindow, rightPressWindow;
    uint8_t leftPressedThisFrame, rightPressedThisFrame;
    uint8_t mouseButtonState;
    uint8_t exitMessageBoxActive, exitPostCloseRequested;
    uint8_t frontMenuActionActive, saveSelectionMode;
    uint32_t frontMenuActionReset, continueCampaignPending;
    uint32_t *menuEditorActive; /* the host's 0x00605A3C */
    uint32_t selectedPeriod;
    uint32_t latestPeriod, campaignMenuMode;
    uint32_t menuCustomScenario, menuMapMode;
    uint32_t menuLoadReturnWindow;
    uint8_t menuAlternateOverlay;
    /* 0x006FDCB4: the briefing flag 0x00418510 clears before 0x004181E0.
       No other owner was found for it, so the dispatch holds the one cell. */
    uint8_t missionBriefingShown;
    char missionAdvanceProfilePath[260];                  /* 0x00EADDA0 */
    /* One report each for the replay row's unbound load owners. */
    uint8_t replayLoadReported, replayMapReported;
    /* Set when a briefing starts from inside the mission frame; the runtime
       is released at the top of the next dispatch frame. */
    uint8_t missionRuntimeReleasePending;
    uint8_t tracedWindow; /* diagnostic: last window written to the log */
    /* Diagnostic: reads the control file from nested modal loops. */
    void (*diagnosticModalFrame)(struct WindowsStartupDispatch *dispatch);
    uint32_t messageBoxDisplayUnavailable, messageBoxDisplayReady;
    /* The modal box 0x00538CD0 over the exit box's cells, for the owners
       that run it themselves while a game is up. */
    MessageBoxModalState modalBox;
    MessageBoxModalOperations modalBoxOperations;
    /* The music fade 0x00F55B8C, speech fade 0x00F55B90 and music block
       0x00F55B94 of the speech screen in window 4 while no mission
       runtime holds them (the start of a briefing). */
    int32_t intermezzoMusicFade, intermezzoSpeechFade;
    int32_t intermezzoSpecialMusic;
    uint32_t campaignStarted;
    /* Receiver of the period intro playback: the dispatch itself. */
    void *campaignIntroPlayer;
    BriefingState briefing;
    struct WindowsMissionRuntime *missionRuntime;
    uint32_t timedTransitionNextWindow;
    int32_t timedTransitionDeadline;
    int32_t timedTransitionStarted;
    int32_t menuFocusedButton;
    int32_t mainMenuFocusedButton;
    int32_t campaignMenuFocusedButton;
    int32_t mapSelectionFocusedButton;
    int32_t mapSelectionHoveredRow;
    int32_t playerSelectionFocusedButton;
    int32_t familyMessageTextEntry, familyMessagePreviousProfile;
    uint8_t familyMessagePreviousWindow, familyMessageButtonCount;
    uint8_t familyMessageAction, familyMessageFocusedButton;
} WindowsStartupDispatch;

/* Binds the boot/video subset. The caller owns the menu contexts used after
   reaching state zero; this binding does not supply replacement menu logic. */
int32_t WindowsStartupDispatchBind(
    WindowsStartupDispatch *dispatch, WindowsStartupHost *host);
void WindowsStartupDispatchClose(
    WindowsStartupDispatch *dispatch);
void WindowsStartupDispatchFrame(void *userData);
/* File rows 3..5 of the in-game menu: enter the saved-game dialog in the
   native mode (0 save, 1 load, 2 delete) through 0x00402450/40/630. */
/* The modes WindowsStartupDispatchOpenFileDialog takes: the
   saved-game dialog's 0x00402540/0x00402450/0x00402630 and the editor File
   rows Load map 0x00409580 and Save map 0x00409830. */
typedef enum FileDialogOpenMode {
    FileDialogOpenSave = 0,
    FileDialogOpenLoad = 1,
    FileDialogOpenDelete = 2,
    FileDialogOpenMapLoad = 3,
    FileDialogOpenMapSave = 4
} FileDialogOpenMode;
void WindowsStartupDispatchOpenFileDialog(
    WindowsStartupDispatch *dispatch, int32_t mode);
/* File row 2 of the in-game menu: native 0x00418510 over the campaign and
   scene cells this dispatch owns. */
void WindowsStartupDispatchMissionReplay(
    WindowsStartupDispatch *dispatch);
void WindowsStartupDispatchMouse(
    WindowsStartupDispatch *dispatch, UINT message, LPARAM lparam);
void WindowsStartupDispatchCharacter(
    WindowsStartupDispatch *dispatch, WPARAM character);
void WindowsStartupDispatchEscape(
    WindowsStartupDispatch *dispatch);
/* The list scrolls of the saved-game/map file dialogs (0x00402980), the map
   selection (0x0041F460) and the player selection (0x00516890) over this
   dispatch's list state, as their arrow buttons run them; direction 0 moves
   up, 1 down. A changed list requests its redraw. */
void WindowsStartupDispatchScrollFileList(
    WindowsStartupDispatch *dispatch, int32_t direction);
void WindowsStartupDispatchScrollMapList(
    WindowsStartupDispatch *dispatch, int32_t direction);
void WindowsStartupDispatchScrollPlayerList(
    WindowsStartupDispatch *dispatch, int32_t direction);

int32_t WindowsStartupDispatchDiagnosticBeginPeriod(WindowsStartupDispatch *dispatch);
/* Diagnostic: opens the map selection as the front menu (custom maps) or
   the main menu (campaign missions) does, through 0x0041F870. */
void WindowsStartupDispatchDiagnosticOpenMapSelection(
    WindowsStartupDispatch *dispatch, int32_t campaignMode);

/* The campaign unlock 0x0041BAE0 and profile save of Ctrl+Alt+F (0x0041D110)
   and the -debug Ctrl+A key. */
void WindowsStartupHostUnlockCampaign(WindowsStartupHost *host);
void WindowsStartupHostSaveProfile(WindowsStartupHost *host);
