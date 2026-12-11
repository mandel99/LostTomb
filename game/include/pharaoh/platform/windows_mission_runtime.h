#ifndef PHARAOH_PLATFORM_WINDOWS_MISSION_RUNTIME_H
#define PHARAOH_PLATFORM_WINDOWS_MISSION_RUNTIME_H
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/scenario/mission_scene.h"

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
const PharaohMissionScene *pharaoh_windows_mission_runtime_scene(
    const PharaohWindowsMissionRuntime *runtime);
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

/* The live native 0x007027B4 byte (game is a replay) of the loaded scene,
   which 0x00418510 reads and its custom-map branch clears. NULL without a
   runtime or a scene. */
/* Native saved-game write 0x004D4E20 over the loaded scene. Returns 0 when
   the file was written, 1 when it could not be opened. */
int32_t pharaoh_windows_mission_runtime_save_file(
    struct PharaohWindowsMissionRuntime *runtime, const char *path);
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

int32_t pharaoh_windows_mission_runtime_diagnostic_frame_status(const PharaohWindowsMissionRuntime *runtime);
int32_t pharaoh_windows_mission_runtime_diagnostic_begin_game(PharaohWindowsMissionRuntime *);
#endif
