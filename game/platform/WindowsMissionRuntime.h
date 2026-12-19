#pragma once
#include "platform/WindowsStartupHost.h"
#include "scenario/MissionScene.h"
#include "runtime/SmackerWindowVideoStart.h"

typedef struct WindowsMissionRuntime WindowsMissionRuntime;
WindowsMissionRuntime *WindowsMissionRuntimeCreate(
    WindowsStartupHost *host,BriefingState *briefing,uint8_t *window);
void WindowsMissionRuntimeDestroy(WindowsMissionRuntime *runtime);
void WindowsMissionRuntimeBriefing(WindowsMissionRuntime *runtime,
    int32_t mouseX,int32_t mouseY,uint8_t leftPressed,uint8_t rightPressed,
    uint8_t leftDown);
int32_t WindowsMissionRuntimeGameFrame(
    WindowsMissionRuntime *runtime,int32_t mouseX,int32_t mouseY,
    uint8_t leftDown,uint8_t rightWentDown);
/* The modal box 0x00538CD0 the editor's empire button runs at 640x480. */
void WindowsMissionRuntimeBindMessageBox(WindowsMissionRuntime *runtime,
    MessageBoxModalState *state,const MessageBoxModalOperations *operations);
/* The window video and stop 0x00539170 for the message dialog close 0x004C7F30. */
void WindowsMissionRuntimeBindMessageVideo(WindowsMissionRuntime *runtime,
    SmackerWindowVideoState *video,const SmackerWindowVideoStopOperations *stop,
    int32_t (*start)(void *,const char *,int32_t,int32_t,int32_t,int32_t),void *startUser);
/* The message dialog's video flag 0x00D3B180, or NULL without a city. */
const int32_t *WindowsMissionRuntimeMessageVideo(
    WindowsMissionRuntime *runtime);
/* The dialog input 0x004C7770 the video windows 0x13/0x4A run while that
   flag is set; returns 0 when the dialog is unbound. */
int32_t WindowsMissionRuntimeMessageVideoInput(
    WindowsMissionRuntime *runtime,int32_t mouseX,int32_t mouseY);
const MissionScene *WindowsMissionRuntimeScene(
    const WindowsMissionRuntime *runtime);
/* The image drawing context the game frame binds to its back-buffer lock;
   its pixels are the last lock's once the frame has ended. */
struct ImageDrawContext *WindowsMissionRuntimeImageDraw(
    WindowsMissionRuntime *runtime);
/* Native 0x00402E50 with the host's model reloads: the briefing's and the
   Options > Difficulty window's arrows. */
void WindowsAdjustDifficulty(WindowsStartupHost *host,
    const MissionScene *scene,uint8_t window,uint32_t parameter);
/* Process-launch diagnostic: same briefing load and actual continue owner. */
/* The live native 0x006059E8 cell (construction tool), which the load row
   0x00402450 clears before it opens the dialog. NULL without a runtime. */
/* The loaded scene's 0x00E37078, the custom map name a saved game carries
   (64 bytes). NULL without a runtime or a scene. */
char *WindowsMissionRuntimeMapNameCell(
    struct WindowsMissionRuntime *runtime);
/* 0x00418510's custom arm: 0x005405B0(name, mode) over the loaded scene,
   binding the custom-scenario chain on first use. */
void WindowsMissionRuntimeStartCustomMap(
    struct WindowsMissionRuntime *runtime, const char *name, int32_t mode);
int32_t *WindowsMissionRuntimeToolCell(
    struct WindowsMissionRuntime *runtime);
void WindowsMissionRuntimeDiagnosticFlood(struct WindowsMissionRuntime *runtime, int32_t out[3]);
/* Diagnostics: run `count` simulation ticks now, ignoring pause and gate. */
int32_t WindowsMissionRuntimeDiagnosticTicks(struct WindowsMissionRuntime *runtime, int32_t count);
/* Diagnostics: step STEP (0..9) of one tick alone, with the same seed and
   srand logging as the ticks; -1 without a simulation, 0 for an unknown step. */
int32_t WindowsMissionRuntimeDiagnosticTickStep(struct WindowsMissionRuntime *runtime, int32_t step);
/* Diagnostics: rebuild the build menu 0x00404350 and sidebar 0x004051A0. */
void WindowsMissionRuntimeDiagnosticBuildMenu(WindowsMissionRuntime *runtime);
int WindowsMissionRuntimeDiagnosticDispatch(WindowsMissionRuntime *runtime, int32_t event);
/* Diagnostics: post a city message through the loaded simulation. */
int32_t WindowsMissionRuntimeDiagnosticMessage(struct WindowsMissionRuntime *runtime,
    int32_t message, uint32_t argument0, uint32_t argument1, uint8_t forcePopup);
/* The hovered map cells 0x00BCA2C8/0x00BCA2CC; NULL without a runtime. */
int32_t *WindowsMissionRuntimeMouseTile(
    struct WindowsMissionRuntime *runtime, int32_t row);

/* The live native 0x007027B4 byte (game is a replay) of the loaded scene,
   which 0x00418510 reads and its custom-map branch clears. NULL without a
   runtime or a scene. */
/* Native saved-game write 0x004D4E20 over the loaded scene. Returns 0 when
   the file was written, 1 when it could not be opened. */
int32_t WindowsMissionRuntimeSaveFile(
    struct WindowsMissionRuntime *runtime, const char *path);
/* The editor's map save 0x004D5520 over the loaded scene: the 24 chunks of
   the map table into "path". Returns 0 when written, 1 when the file could
   not be opened or the custom-scenario chain is unbound. */
int32_t WindowsMissionRuntimeSaveMap(
    struct WindowsMissionRuntime *runtime, const char *path);
/* The scene cells of the editor's save validation 0x00409830: the terrain,
   the grid origin, the scenario's fixed points and the terrain kind rules.
   The caller binds the dialog cells and operations. 0 while unbound. */
struct EditorValidationMap;
int32_t WindowsMissionRuntimeBindMapValidation(
    struct WindowsMissionRuntime *runtime, struct EditorValidationMap *map);
/* The editor's map load 0x004DE600 for the name in 0x00E37078. Returns 0
   when the custom-scenario chain is unbound. */
int32_t WindowsMissionRuntimeLoadMap(
    struct WindowsMissionRuntime *runtime);
/* Native saved-game load 0x004D5100 over the loaded scene. Returns 0 when
   the file was read, 1 when it could not be opened or the city simulation
   that owns the undo link queues is not bound. */
int32_t WindowsMissionRuntimeLoadFile(
    struct WindowsMissionRuntime *runtime, const char *path);
MissionRecordsState *WindowsMissionRuntimeMissionRecords(
    WindowsMissionRuntime *runtime);
MissionSpecialPositions *WindowsMissionRuntimeSpecialPositions(
    WindowsMissionRuntime *runtime);
uint8_t *WindowsMissionRuntimeReplayCell(
    struct WindowsMissionRuntime *runtime);

/* The runtime's music fade 0x00F55B8C, speech fade 0x00F55B90 and music
   block 0x00F55B94 (special music playing). */
typedef struct WindowsMissionMusicCells {
    int32_t *musicFade, *speechFade, *specialMusic;
} WindowsMissionMusicCells;
WindowsMissionMusicCells WindowsMissionRuntimeMusicCells(
    WindowsMissionRuntime *runtime);
/* The campaign owners the continue 0x00418220 of window 0x34 reaches:
   0x004188F0 stores the mission records and 0x004181E0 starts the next
   briefing. */
typedef struct WindowsMissionCampaignHooks {
    void *userData;
    void (*storeMissionRecords)(void *userData); /* 0x004188F0 */
    void (*beginBriefing)(void *userData);        /* 0x004181E0 */
} WindowsMissionCampaignHooks;
void WindowsMissionRuntimeBindCampaignHooks(
    WindowsMissionRuntime *runtime,
    const WindowsMissionCampaignHooks *hooks);
/* Window 0x34, the mission choice, as the native frame runs it: the
   background 0x0041AAA0 when a redraw is due, the foreground of 0x004D75D0
   (accept button once a choice is picked, markers 0x00419140) and the
   input of 0x004D8310 (accept 0x00418220, else the pick 0x00419090). */
void WindowsMissionRuntimeMissionChoice(
    WindowsMissionRuntime *runtime,int32_t mouseX,int32_t mouseY,
    uint8_t leftPressed,uint8_t leftReleased,uint8_t leftDown);

int32_t WindowsMissionRuntimeDiagnosticFrameStatus(const WindowsMissionRuntime *runtime);
int32_t WindowsMissionRuntimeDiagnosticBeginGame(WindowsMissionRuntime *);
