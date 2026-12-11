#ifndef PHARAOH_PLATFORM_WINDOWS_GAME_INPUT_H
#define PHARAOH_PLATFORM_WINDOWS_GAME_INPUT_H

#include "pharaoh/runtime/mouse_update.h"
#include "pharaoh/runtime/sound_file_table.h"
#include "pharaoh/runtime/sound_effect_initialization.h"
#include "pharaoh/runtime/building_sound_files.h"
#include "pharaoh/runtime/sprite_sound_leaves.h"
#include "pharaoh/runtime/music_manager.h"

struct PharaohWindowsStartupHost;

typedef struct PharaohWindowsGameInput {
    PharaohMouseUpdateState mouse;
    PharaohSoundFileTable files;
    PharaohSoundEffectFileIds effects;
    PharaohBuildingSoundBank building_sounds[PHARAOH_BUILDING_SOUND_BANK_COUNT];
    uint32_t walker_sounds[165];             /* 0x00F54120 */
    PharaohSoundVariants environment_sounds[6]; /* 0x00F54550 */
    PharaohSoundEffectPlayRequest request;
    uint32_t table_bytes;
    uint8_t files_initialized,left_message;
} PharaohWindowsGameInput;

/* Actual window-message WORD coordinates and raw button BYTE. */
void pharaoh_windows_game_input_message(PharaohWindowsGameInput *,
    uint32_t message,intptr_t parameter);
PharaohMouseUpdateStatus pharaoh_windows_game_input_update(
    PharaohWindowsGameInput *,struct PharaohWindowsStartupHost *);
void pharaoh_windows_game_input_effect(PharaohWindowsGameInput *,
    struct PharaohWindowsStartupHost *,int32_t slot);
void pharaoh_windows_game_input_bind_sound(PharaohWindowsGameInput *,
    struct PharaohWindowsStartupHost *,PharaohSoundEffectRequestState *,
    PharaohDigitalSoundDeviceContext *);
/* The walker sample channels of 0x0053B130 (0x00F54120), or NULL before they load. */
const int32_t *pharaoh_windows_game_input_walker_sounds(const PharaohWindowsGameInput *);
/* The ambient terrain rows 0x00F54550 (twelve DWORDs each) and building rows
   0x00F54670 (five DWORDs each); NULL until the sound catalogs are loaded. */
const int32_t *pharaoh_windows_game_input_ambient_sounds(const PharaohWindowsGameInput *,
    const int32_t **building_rows);
/* The music manager 0x00E39180 and the post-track delay 0x00F55B98 the
   sound initialization 0x005394F0 configures; NULL until it has run. */
PharaohMusicManager *pharaoh_windows_game_input_music(
    const PharaohWindowsGameInput *,uint32_t **delay_ms);
void pharaoh_windows_game_input_close(PharaohWindowsGameInput *,
    struct PharaohWindowsStartupHost *);

/* Diagnostic log line: OutputDebugString, and appended to the file named by
   LOSTTOMB_DIAGNOSTIC_LOG when that variable is set. */
void pharaoh_windows_diagnostic_log(const char *line);
/* Diagnostic-only: nonzero while LOSTTOMB_DIAGNOSTIC_MOUSE drives the mouse. */
int32_t pharaoh_windows_game_input_diagnostic_mouse_active(void);
/* Diagnostic-only: nonzero once the scripted mouse has held its last event
   for 60 updates, so a run without a capture can close its window. */
int32_t pharaoh_windows_game_input_diagnostic_mouse_finished(void);
/* Frames counted by the scripted diagnostic mouse (LOSTTOMB_DIAGNOSTIC_MOUSE). */
uint32_t pharaoh_windows_game_input_diagnostic_mouse_frame(void);
/* LOSTTOMB_DIAGNOSTIC_CONTROL only: the scripted cursor (logical pixels) and
   raw button bits (bit0 left, bit1 right) from the next update on. */
void pharaoh_windows_game_input_diagnostic_mouse_set(int32_t x, int32_t y,
    uint8_t buttons);

#endif
