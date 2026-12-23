#pragma once

#include "runtime/ApplicationStartup.h"
#include "runtime/ApplicationWindowStartup.h"
#include "runtime/ApplicationSettingsShutdown.h"
#include "runtime/GraphicsStartup.h"
#include "runtime/StartupAssetLoading.h"
#include "runtime/BuildingModelLoading.h"
#include "runtime/FigureModelLoading.h"
#include "runtime/TaxSentimentModel.h"
#include "runtime/TradeRecommendations.h"
#include "runtime/EventReasonPhrases.h"
#include "assets/SpriteLibraries.h"
#include "platform/WindowsBink.h"
#include "runtime/StatusLogFormat.h"
#include "scenario/CampaignStart.h"
#include "scenario/CampaignFile.h"
#include "scenario/CampaignRecords.h"
#include "scenario/CampaignProfileLoad.h"
#include "ui/HighScores.h"
#include "ui/MainMenuOpen.h"
#include "ui/MessageBox.h"
#include "ui/PlayerSelection.h"
#include "ui/CustomMapSelection.h"
#include "platform/WindowsStartupFiles.h"
#include "platform/WindowsSound.h"
#include "ui/Briefing.h"
#include "ui/GenericButtonFocus.h"
#include "runtime/FileMediaRoot.h"
#include "runtime/FileDirectoryReset.h"
#include "platform/WindowsCrtRuntime.h"
#include "ui/BriefingHint.h"
#include "ui/RichText.h"
#include "runtime/TextInputState.h"

enum { WindowsDefaultNameCapacity = 4096 };
enum {
    WindowsStartupImageCapacity = SpriteManagerImageCount,
    WindowsStartupTagCapacity = 0x394
};

typedef struct WindowsStartupHost {
    FileReadOperations fileOperations;
    FileSizeOperations fileSizeOperations;
    TextFileOperations textOperations;
    SettingsIniOperations iniOperations;
    StartupMediaProbeOperations mediaOperations;
    StatusLogAppendOperations logAppendOperations;
    StatusLogFormatOperations logFormatOperations;
    StatusLogAppendState logAppendState;
    StatusLogFormatState logFormatState;
    WindowsStartupFileStatus fileStatus;
    FileReadContext files;
    FileSizeContext fileSize;
    SettingsLoadContext settingsContext;
    TextLoadContext textContext;
    ApplicationConfiguration configuration;
    GraphicsStartupState graphics;
    int32_t applicationPaused; /* 0x00E39128, minimized or surfaces lost */
    /* 0x006FDCB4: the carried-legion tutorial message was posted; the
       briefing step 0x00418510 clears it before 0x004181E0. */
    uint8_t legionMessagePosted;
    GraphicsStartupOperations graphicsOperations;
    ApplicationDirectoryOperations directoryOperations;
    ApplicationWindowOperations windowOperations;
    ApplicationWindowStartupOperations windowStartupOperations;
    ApplicationWindowStartupStorage windowStartup;
    ApplicationWindowStartupState windowStartupCells; /* into windowStartup */
    /* Actual shared D3B364..384 values live in windowStartup above. */
    RandomGeneratorContext gameRandomGenerator;
    uint32_t gameRandomPool[RandomPoolLength];
    int32_t gameRandomPoolIndex;
    uint8_t gameRandomReady; /* C binding readiness, not a Native global */
    GameDataLoadState gameDataState;
    GameDataLoadContext gameData;
    SpritePixelMemoryOperations spriteMemoryOperations;
    SpritePixelLoadContext spritePixels;
    SpriteLibraryReadContext spriteReader;
    SpriteLibraryLoadContext spriteLibraries;
    StartupAssetState assetState;
    StartupAssetOperations startupAssetOperations;
    StartupAssetLoadContext startupAssetContext;
    BuildingModelLoadContext buildingModelContext;
    FigureModelLoadContext figureModelContext;
    ModelTextOperations modelTextOperations;
    ModelTextLoad modelText;
    TaxSentimentModelLoadContext taxModelContext;
    TradeModelLoadContext tradeModelContext;
    int32_t tradeRecommendations[TradeRecommendationRows]
                                 [TradeRecommendationColumns];
    CampaignFileOperations campaignFileOperations;
    EventReasonPhraseOperations eventReasonOperations;
    EventReasonPhraseContext eventReasonContext;
    EventReasonPhraseTable eventReasonTable;
    BuildingModelTable buildingModels;
    HouseModelTable houseModels;
    FigureModelTable figureModels;
    EnemyModelTable enemyModels;
    TaxSentimentModel taxModel;
    Campaign campaign;
    uint16_t campaignProfileSuffix[CampaignProfileSuffixWords];
    char startupModelMismatchText[160];
    SpriteLibraryResetState *loadedLibraries;
    SpriteImageRecordContext *spriteImages;
    SpriteTagRecord *spriteTags;
    /* The read cursor 0x00D3B5F4 that 0x0053DFF0 advances over a
       library's pixel data; the libraries' pixel total is separate. */
    uint32_t spritePixelCursor;
    uint8_t mapInfo[MapInfoSettingsBytes];
    WindowsBink bink;
    WindowsSound sound;
    VideoPlayerBackend binkPlayer;
    VideoLoopOperations videoLoop;
    VideoOpenOperations videoOpen;
    WindowsVideoBlit videoBlit;
    DigitalSoundDeviceState *videoSoundDevice;
    GraphicsWindowRect videoScreenBounds;
    VideoRuntimeState videoRuntime;
    uint32_t videoTransitionActive;
    /* The window video 0x00538DC0 that in-game owners start, bound by the
       startup dispatch: its mode F54118 and the clear 0x004CF1C0. */
    void *windowVideoUser;
    int32_t *windowVideoMode;
    void (*windowVideoClear)(void *userData);
    int32_t (*windowVideoStart)(void *userData, const char *path, int32_t x, int32_t y,
        int32_t flags, int32_t returnWindow);
    /* The high-score table 0x00D38708 and the mission advance 0x00418640
       of window 0x33, bound by the startup dispatch. */
    HighScoresState *highScores;
    const HighScoresOperations *highScoresOperations;
    void *missionAdvanceUser;
    void (*missionAdvance)(void *userData);
    /* 0x007027B4 and 0x00E37078 are single native globals; a mission scene
       is created per briefing, so they live here while no scene exists. */
    uint8_t gameIsReplay;
    char scenarioName[64];
    /* 0x006FDCB8 (savings and best legions of the finished mission) and the
       special building positions 0x0070278C, which the next mission's start
       0x00418BF0 reads. */
    MissionCarryRecords missionFinished;
    MissionSpecialPositions specialPositions;
    /* The defeat dialog: 0x004183D0 fills 0x00EA1380 before the dialog, which
       offers the replay 0x00418510 only when it is set. */
    uint8_t replayAvailable;
    void *missionReplayUser;
    void (*missionReplay)(void *userData);
    uint8_t (*missionReplayAvailable)(void *userData);
    /* 0x00700998: the path of the last replay autosave, which the startup
       dispatch owns (its file dialog reads it); the mission frame writes it. */
    char *replaySavePath;
    int32_t spriteClipLeft, spriteClipTop, spriteClipRight, spriteClipBottom;
    uint8_t spriteClipEnabled;
    uint8_t shutdownRequested;
    uint8_t startupVideoStarted;
    uint8_t currentWindowId;
    uint8_t gameFrameLocked;
    uint8_t *gameFramePixels;
    int32_t gameFramePitchBytes;
    uint8_t *gameFrameStagingPixels;
    size_t gameFrameStagingCapacity;
    /* Set when a sprite was drawn straight onto the back surface outside a
       game frame (the window 4 backdrop 0x0041A850). The native keeps one back
       buffer, so the next game frame (window 0x33) draws over that image. */
    uint8_t gameFrameStagingStale;
    uint8_t *gameFrameDestinationPixels;
    int32_t gameFrameDestinationPitchBytes;
    uint32_t gameFrameDestinationBits;
    struct ImageDrawContext *gameImageDraw;
    struct WindowsCityUi *cityUi;
    struct WindowsGameInput *gameInput;
    uint8_t *nativeForceRefresh; /* borrowed dispatch.refresh.forceRefresh, E38DC8 */
    const uint32_t *platformCombinedElapsedMs; /* 0x00E39104 */
    uint32_t cityScrollRequested; /* E38DCC; camera scroll request */
    /* The arrow-key scroll flags the window procedure 0x00414CD0 sets on
       every WM_KEYDOWN (0x00415A82 and its siblings); 0x004CF660 consumes them. */
    uint32_t keyScrollEast;  /* 0x00E92E2C, VK_RIGHT */
    uint32_t keyScrollWest;  /* 0x00E92E30, VK_LEFT */
    uint32_t keyScrollSouth; /* 0x00E92E34, VK_DOWN */
    uint32_t keyScrollNorth; /* 0x00E92E38, VK_UP */
    CampaignIndex campaignIndex;
    uint32_t cityStateWords[CampaignCityStateStrideWords];
    SettingsFile settings;
    /* 0x00605A3C, the one cell of this DWORD: the front menu's custom-map
       arm 0x00418051 sets it to 1 and the replay row 0x004185DE clears it;
       the map and city code read 1 as the editor. */
    uint32_t editorActive;
    SettingsMenuIndexes menuIndexes;
    int16_t menuIndexCells[6];
    TextCatalogStorage textStorage;
    TextCatalog textCatalog;
    TextSelection textSelection;
    uint32_t bitmapCurrentGlyph;
    int32_t buttonParameter,buttonSecondaryParameter; /* D3B198/D3B194 */
    /* Opens the main-menu window (native 004CB6A0), set by the startup dispatch. */
    void (*openMainMenu)(void *userData);
    void *openMainMenuUser;
    TextInputState textInput;
    TextInputGlobals textInputGlobals;
    BitmapTextDrawGlobals textDrawGlobals; /* textInput.drawing */
    BitmapFont bitmapFonts[8];
    int32_t bitmapCenterOffset;
    /* Native number[256], encoded[100], wrapped-line[200], in address order. */
    char bitmapTextBuffers[256 + 100 + 200];
    StartupMediaDriveState mediaDrive;
    SettingsDefaultNameDestinations defaultNames;
    char defaultName1[WindowsDefaultNameCapacity];
    char defaultName2[WindowsDefaultNameCapacity];
    char defaultName3[WindowsDefaultNameCapacity];
    char defaultName4[WindowsDefaultNameCapacity];
    uint8_t campaignStatus;
    uint32_t startupFinalizationFlag;
    uint8_t detectedDriveLetter;
    /* The native file-path scratch is one set of globals: the stored extension
       and the 40-byte fallback path 0x004CE100 reads, the CRT error cell and
       the startup directory the reset restores. One owner serves the startup
       dispatch and the mission runtime, which borrows these. */
    FilePathState filePath;
    CrtErrorState crtError;
    uint32_t crtDosError;   /* the cells crtError points at */
    int32_t crtErrnoValue;
    /* The CRT descriptor table and heap globals the saved-game write runs
       on. One process owner, bound over the errno cells above. */
    WindowsCrtRuntime crt;
    FileMediaRootContext mediaRoot;
    FileDirectoryResetContext directoryReset;
    char startupDirectory[260];
    char startupDirectoryDetail[260];
    char mediaRootPath[263];
} WindowsStartupHost;

typedef struct WindowsBriefingRenderer {
    WindowsStartupHost *host;
    BriefingState *state;
    const uint32_t *campaignMode;
    const BriefingHintContext *hint;
    const uint8_t *decimalTail;
    BriefingMessage message;
    RichTextState text;
} WindowsBriefingRenderer;

/* Drawing endpoints only. Bind the real mission-entry load callback separately
 * before the first draw; renderer/contexts and text allocations remain live. */
void WindowsStartupHostDrawImageButtons(
    WindowsStartupHost *host,int32_t x,int32_t y,
    ImageButtonRecord *buttons,int32_t count);
/* The image draw 0x0053E590 on the sprite object 0x00F55BB0 outside a
   game frame: the same menu sprite path the briefing background takes. */
void WindowsStartupHostDrawImage(WindowsStartupHost *host,
    int32_t image,int32_t x,int32_t y);
/* 0x00539B20: the mission speech file under audio\voice\mission\ on the
   speech stream, at the speech volume. Returns 0 when speech is off, -1
   when the file is missing. */
int32_t WindowsStartupHostPlayMissionSpeech(
    WindowsStartupHost *host,const char *file);

void WindowsStartupHostBindBriefingRenderer(
    WindowsBriefingRenderer *renderer,WindowsStartupHost *host,
    BriefingState *state,const uint32_t *campaignMode,
    const BriefingHintContext *hint,const uint8_t *decimalTail,
    BriefingOperations *operations);

/* Binds real Win32/CRT adapters to the native settings and text startup. */
ApplicationConfigurationResult WindowsStartupHostLoad(
    WindowsStartupHost *host);

/* Performs the native window and DirectDraw session setup after configuration.
   The clean preview intentionally uses windowed presentation at the saved
   display resolution. */
int32_t WindowsStartupHostOpenWindow(
    WindowsStartupHost *host, void *instance,
    ApplicationWindowProcedure windowProcedure);

/* Loads the startup DAT and SG3 assets with the typed game-data readers.
   Presentation of the loading screen remains a separate raster owner. */
int32_t WindowsStartupHostLoadAssets(
    WindowsStartupHost *host);

/* Reads the native pre-intro model, campaign, trade and reason data while the
   final loading background is still presented. */
int32_t WindowsStartupHostLoadPreIntroData(
    WindowsStartupHost *host);

/* Plays the native startup Bink after graphics and assets are initialized. */
int32_t WindowsStartupHostPlayIntro(
    WindowsStartupHost *host);
int32_t WindowsStartupHostPlayMovie(
    WindowsStartupHost *host, const char *filename,
    int32_t x, int32_t y);

/* Refreshes the primary-surface origin after native window-position messages. */
int32_t WindowsStartupHostRefreshVideoBounds(
    WindowsStartupHost *host);

/* Re-presents the last startup loading frame after a Win32 paint message. */
void WindowsStartupHostPresentLoading(
    WindowsStartupHost *host);

void WindowsStartupHostPresentFrame(
    WindowsStartupHost *host);

/* Loaded native font asset view (tags634..641); glyphs share host state. */
const BitmapFont *WindowsStartupHostNativeFont(
    WindowsStartupHost *, int32_t tag);

/* Locks the existing native-format 16-bit offscreen surface once for a full
 * city frame. No menu sprite helper may run until end_game_frame. */
int32_t WindowsStartupHostBeginGameFrame(
    WindowsStartupHost *host, uint8_t **pixels, int32_t *pitchBytes);
void WindowsStartupHostEndGameFrame(
    WindowsStartupHost *host);

/* The caret 0x00537140 of the active text field (cheat prompt, file names). */
void WindowsStartupHostDrawTextCaret(WindowsStartupHost *host,
    int32_t x, int32_t y, uint16_t color);

/* Debug-only F12 capture target: writes the fully composed 16-bit backbuffer
   as a BMP without changing the presentation path. */
int32_t WindowsStartupHostCaptureFrame(
    WindowsStartupHost *host, const char *path);

/* Ends loading before UpdateWindow or a video loop can process paint messages. */
void WindowsStartupHostFinishLoading(
    WindowsStartupHost *host);
/* NULL until the real startup4CDD60 producer has completed. */
const RandomGeneratorContext *WindowsStartupHostGameRandom(
    WindowsStartupHost *host);

/* Presents the SG3 logo/front-menu background at the logical UI origin.
   Foreground menu widgets remain with their own renderer. */
void WindowsStartupHostDrawBootBackground(
    WindowsStartupHost *host, uint8_t windowId);

/* The full-screen pictures and the notice of the windows 0x37..0x3A
   (0x00417E80/0x00417EB0/0x00417EE0/0x00417F10). */
void WindowsStartupHostDrawEndPicture(
    WindowsStartupHost *host, uint8_t windowId);
void WindowsStartupHostDrawBootForeground(
    WindowsStartupHost *host, int32_t focusedButton);
void WindowsStartupHostDrawPlayerSelection(
    WindowsStartupHost *host,
    const PlayerSelectionState *selection, int32_t focusedButton);
void WindowsStartupHostDrawPlayerNameInput(
    WindowsStartupHost *host,
    const PlayerSelectionState *selection,
    int32_t listButtonFocused);
void WindowsStartupHostDrawPlayerNameChoices(
    WindowsStartupHost *host,
    const PlayerSelectionState *selection, int32_t focusedButton);
void WindowsStartupHostDrawFamilyMessage(
    WindowsStartupHost *host, int32_t textEntry,
    int32_t buttonCount, int32_t focusedButton);
/* WindowDisplayConfirm: the background 0x00534540 and the OK button
   0x005345A0, focused when focusedButton is 1. */
void WindowsStartupHostDrawDisplayConfirmation(
    WindowsStartupHost *host, RichTextState *wordMetrics,
    int32_t focusedButton);
void WindowsStartupHostDrawMainMenu(
    WindowsStartupHost *host, const MainMenuWindowState *state,
    const char *playerName, int32_t focusedButton);
void WindowsStartupHostDrawCampaignMenu(
    WindowsStartupHost *host, const char *playerName,
    int32_t selectedPeriod,
    int32_t latestPeriod, int32_t campaignMode,
    int32_t focusedButton);
void WindowsStartupHostDrawCustomMapList(
    WindowsStartupHost *host, const char *playerName,
    const CustomMapSelectionState *selection, int32_t campaignMode,
    int32_t returnsToFrontMenu, int32_t mapMode,
    int32_t focusedButton, int32_t hoveredRow);
/* Native 0x004C8070 over the host's live glyph and sprite leaves, for a
   caller that owns the rich-text metrics (clip: left, top, right, bottom).
   Returns the line count the draw produced. */
struct RichTextState;
int32_t WindowsStartupHostDrawRichText(WindowsStartupHost *host,
    struct RichTextState *rich,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t calculate,int32_t flags,int32_t normalFont,
    int32_t linkFont,int32_t scroll,int32_t viewportLines,const int32_t clip[4]);
/* The sprite and glyph leaves of 0x004C8070 for a caller that sets the shared
   state's fonts, scroll and colour itself (the active tooltip 0x004CABD0). */
struct RichTextOperations;
void WindowsStartupHostRichTextOperations(WindowsStartupHost *host,
    struct RichTextState *rich,struct RichTextOperations *operations);

/* Native 0x00532340 (window 13). dialogMode is the native 0x00D3B1C0 cell
   (0 save, 1 load, 2 delete), noticeCountdown the 0x00D3B1B3 byte the draw
   decrements, nameField 0x00E37100, buttons the table 0x005C79F0 and
   scrollMode 0x006059EC. */
void WindowsStartupHostDrawSavedGameList(
    WindowsStartupHost *host, const FileList *files,
    int32_t firstVisible, int32_t hoveredRow, int32_t dialogMode,
    uint8_t *noticeCountdown, const char *nameField,
    ImageButtonRecord *buttons, int32_t scrollMode);
/* Native 0x005325F0 (window 16, the editor's map file dialog) over the same
   list cells: the names without their extension, the title by dialogMode
   (0 save, 1 load), nameField 0x00E37078 and buttons the table 0x005C7A80. */
void WindowsStartupHostDrawMapFileList(
    WindowsStartupHost *host, const FileList *files,
    int32_t firstVisible, int32_t hoveredRow, int32_t dialogMode,
    uint8_t *noticeCountdown, const char *nameField,
    ImageButtonRecord *buttons, int32_t scrollMode);
int32_t WindowsStartupHostDrawMessageBox(
    WindowsStartupHost *host, MessageBoxState *state,
    const char *title, const char *body, uint32_t type);
void WindowsStartupHostBindHighScores(
    WindowsStartupHost *host, HighScoresOperations *operations);
