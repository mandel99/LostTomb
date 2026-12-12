#ifndef PHARAOH_PLATFORM_WINDOWS_MISSION_RUNTIME_H
#define PHARAOH_PLATFORM_WINDOWS_MISSION_RUNTIME_H
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/runtime/smacker_window_video_start.h"

typedef struct PharaohWindowsMissionRuntime PharaohWindowsMissionRuntime;
PharaohWindowsMissionRuntime *pharaoh_windows_mission_runtime_create(
    PharaohWindowsStartupHost *host,PharaohBriefingState *briefing,uint8_t *window);
void pharaoh_windows_mission_runtime_destroy(PharaohWindowsMissionRuntime *runtime);
void pharaoh_windows_mission_runtime_briefing(PharaohWindowsMissionRuntime *runtime,
    int32_t mouse_x,int32_t mouse_y,uint8_t left_pressed,uint8_t right_pressed,
    uint8_t left_down);
int32_t pharaoh_windows_mission_runtime_game_frame(
    PharaohWindowsMissionRuntime *runtime,int32_t mouse_x,int32_t mouse_y,
    uint8_t left_down,uint8_t right_went_down);
/* The modal box 0x00538CD0 the editor's empire button runs at 640x480. */
void pharaoh_windows_mission_runtime_bind_message_box(PharaohWindowsMissionRuntime *runtime,
    PharaohMessageBoxModalState *state,const PharaohMessageBoxModalOperations *operations);
/* The window video and stop 0x00539170 for the message dialog close 0x004C7F30. */
void pharaoh_windows_mission_runtime_bind_message_video(PharaohWindowsMissionRuntime *runtime,
    PharaohSmackerWindowVideoState *video,const PharaohSmackerWindowVideoStopOperations *stop);
/* The message dialog's video flag 0x00D3B180, or NULL without a city. */
const int32_t *pharaoh_windows_mission_runtime_message_video(
    PharaohWindowsMissionRuntime *runtime);
/* The dialog input 0x004C7770 the video windows 0x13/0x4A run while that
   flag is set; returns 0 when the dialog is unbound. */
int32_t pharaoh_windows_mission_runtime_message_video_input(
    PharaohWindowsMissionRuntime *runtime,int32_t mouse_x,int32_t mouse_y);
const PharaohMissionScene *pharaoh_windows_mission_runtime_scene(
    const PharaohWindowsMissionRuntime *runtime);
/* The image drawing context the game frame binds to its back-buffer lock;
   its pixels are the last lock's once the frame has ended. */
struct PharaohImageDrawContext *pharaoh_windows_mission_runtime_image_draw(
    PharaohWindowsMissionRuntime *runtime);
/* Native 0x00402E50 with the host's model reloads: the briefing's and the
   Options > Difficulty window's arrows. */
void pharaoh_windows_adjust_difficulty(PharaohWindowsStartupHost *host,
    const PharaohMissionScene *scene,uint8_t window,uint32_t parameter);
/* Process-launch diagnostic: same briefing load and actual continue owner. */
/* The live native 0x006059E8 cell (construction tool), which the load row
   0x00402450 clears before it opens the dialog. NULL without a runtime. */
/* The loaded scene's 0x00E37078, the custom map name a saved game carries
   (64 bytes). NULL without a runtime or a scene. */
char *pharaoh_windows_mission_runtime_map_name_cell(
    struct PharaohWindowsMissionRuntime *runtime);
/* 0x00418510's custom arm: 0x005405B0(name, mode) over the loaded scene,
   binding the custom-scenario chain on first use. */
void pharaoh_windows_mission_runtime_start_custom_map(
    struct PharaohWindowsMissionRuntime *runtime, const char *name, int32_t mode);
int32_t *pharaoh_windows_mission_runtime_tool_cell(
    struct PharaohWindowsMissionRuntime *runtime);
/* The hovered map cells 0x00BCA2C8/0x00BCA2CC; NULL without a runtime. */
int32_t *pharaoh_windows_mission_runtime_mouse_tile(
    struct PharaohWindowsMissionRuntime *runtime, int32_t row);

/* The live native 0x007027B4 byte (game is a replay) of the loaded scene,
   which 0x00418510 reads and its custom-map branch clears. NULL without a
   runtime or a scene. */
/* Native saved-game write 0x004D4E20 over the loaded scene. Returns 0 when
   the file was written, 1 when it could not be opened. */
int32_t pharaoh_windows_mission_runtime_save_file(
    struct PharaohWindowsMissionRuntime *runtime, const char *path);
/* The editor's map save 0x004D5520 over the loaded scene: the 24 chunks of
   the map table into "path". Returns 0 when written, 1 when the file could
   not be opened or the custom-scenario chain is unbound. */
int32_t pharaoh_windows_mission_runtime_save_map(
    struct PharaohWindowsMissionRuntime *runtime, const char *path);
/* The scene cells of the editor's save validation 0x00409830: the terrain,
   the grid origin, the scenario's fixed points and the terrain kind rules.
   The caller binds the dialog cells and operations. 0 while unbound. */
struct PharaohEditorValidationMap;
int32_t pharaoh_windows_mission_runtime_bind_map_validation(
    struct PharaohWindowsMissionRuntime *runtime, struct PharaohEditorValidationMap *map);
/* The editor's map load 0x004DE600 for the name in 0x00E37078. Returns 0
   when the custom-scenario chain is unbound. */
int32_t pharaoh_windows_mission_runtime_load_map(
    struct PharaohWindowsMissionRuntime *runtime);
/* Native saved-game load 0x004D5100 over the loaded scene. Returns 0 when
   the file was read, 1 when it could not be opened or the city simulation
   that owns the undo link queues is not bound. */
int32_t pharaoh_windows_mission_runtime_load_file(
    struct PharaohWindowsMissionRuntime *runtime, const char *path);
PharaohMissionRecordsState *pharaoh_windows_mission_runtime_mission_records(
    PharaohWindowsMissionRuntime *runtime);
PharaohMissionSpecialPositions *pharaoh_windows_mission_runtime_special_positions(
    PharaohWindowsMissionRuntime *runtime);
uint8_t *pharaoh_windows_mission_runtime_replay_cell(
    struct PharaohWindowsMissionRuntime *runtime);

/* The runtime's music fade 0x00F55B8C, speech fade 0x00F55B90 and music
   block 0x00F55B94 (special music playing). */
typedef struct PharaohWindowsMissionMusicCells {
    int32_t *music_fade, *speech_fade, *special_music;
} PharaohWindowsMissionMusicCells;
PharaohWindowsMissionMusicCells pharaoh_windows_mission_runtime_music_cells(
    PharaohWindowsMissionRuntime *runtime);
/* The campaign owners the continue 0x00418220 of window 0x34 reaches:
   0x004188F0 stores the mission records and 0x004181E0 starts the next
   briefing. */
typedef struct PharaohWindowsMissionCampaignHooks {
    void *user_data;
    void (*store_mission_records)(void *user_data); /* 0x004188F0 */
    void (*begin_briefing)(void *user_data);        /* 0x004181E0 */
} PharaohWindowsMissionCampaignHooks;
void pharaoh_windows_mission_runtime_bind_campaign_hooks(
    PharaohWindowsMissionRuntime *runtime,
    const PharaohWindowsMissionCampaignHooks *hooks);
/* Window 0x34, the mission choice, as the native frame runs it: the
   background 0x0041AAA0 when a redraw is due, the foreground of 0x004D75D0
   (accept button once a choice is picked, markers 0x00419140) and the
   input of 0x004D8310 (accept 0x00418220, else the pick 0x00419090). */
void pharaoh_windows_mission_runtime_mission_choice(
    PharaohWindowsMissionRuntime *runtime,int32_t mouse_x,int32_t mouse_y,
    uint8_t left_pressed,uint8_t left_released,uint8_t left_down);

int32_t pharaoh_windows_mission_runtime_diagnostic_frame_status(const PharaohWindowsMissionRuntime *runtime);
int32_t pharaoh_windows_mission_runtime_diagnostic_begin_game(PharaohWindowsMissionRuntime *);
#endif
