#ifndef PHARAOH_RUNTIME_APPLICATION_WINDOW_STARTUP_H
#define PHARAOH_RUNTIME_APPLICATION_WINDOW_STARTUP_H

#include "pharaoh/runtime/application_display_startup.h"
#include "pharaoh/runtime/application_startup.h"
#include "pharaoh/runtime/application_window.h"
#include "pharaoh/runtime/video_player.h"
#include "pharaoh/runtime/random_generator.h"

#include <stddef.h>

enum {
    PHARAOH_APPLICATION_WINDOW_RESET_FLAG_COUNT = 4,
    PHARAOH_APPLICATION_WINDOW_RESET_WORD_COUNT = 4,
    PHARAOH_APPLICATION_VIDEO_PLAYER_NATIVE_BYTES = 0x1c
};

typedef PharaohRandomGeneratorValues PharaohApplicationRandomGeneratorState;

typedef struct PharaohApplicationWindowResetState {
    /* These slots retain the native widths/order; their wider game meanings
       have not been established from the current type export. */
    uint8_t pre_window_flags[PHARAOH_APPLICATION_WINDOW_RESET_FLAG_COUNT];
    uint8_t pre_window_status;
    int32_t pre_window_words[PHARAOH_APPLICATION_WINDOW_RESET_WORD_COUNT];
} PharaohApplicationWindowResetState;

/* The host's storage of the values the window startup initializes. */
typedef struct PharaohApplicationWindowStartupStorage {
    PharaohApplicationDirectoryState directory;
    char directory_path[PHARAOH_APPLICATION_DIRECTORY_BYTES];
    uint32_t runtime_errno;
    PharaohApplicationWindowState window;
    PharaohInitialWindowGeometry geometry;
    PharaohApplicationRandomGeneratorState random_generator;
    PharaohApplicationWindowResetState reset_state;
    PharaohVideoPlayer *video_player;
} PharaohApplicationWindowStartupStorage;

/* The cells 0x004CF960 writes, each aimed at the host's storage. */
typedef struct PharaohApplicationWindowStartupState {
    PharaohApplicationDirectoryState *directory; /* path 0x00E36B94 */
    /* window handle E39140, module handle E39144, cursors E39090..E390D8 */
    PharaohApplicationWindowState *window;
    PharaohInitialWindowGeometry *geometry; /* C-only copy [scratch] */
    PharaohApplicationRandomGeneratorState *random_generator; /* 0x00D3B364 */
    /* flags D3B494..D3B497, status E38E4C, words D3B518/D3B508/D3B510/E38E14 */
    PharaohApplicationWindowResetState *reset_state;
    PharaohVideoPlayer **video_player; /* 0x006FDC54 */
} PharaohApplicationWindowStartupState;

/* The native seeds 0x00D3B37C..0x00D3B384 lie at the end of the generator
   values 0x00D3B364. */
_Static_assert(offsetof(PharaohApplicationRandomGeneratorState, seed_3) == 0x18,
    "native seed 3 cell");
_Static_assert(offsetof(PharaohApplicationRandomGeneratorState, seed_2) == 0x1C,
    "native seed 2 cell");
_Static_assert(offsetof(PharaohApplicationRandomGeneratorState, seed_1) == 0x20,
    "native seed 1 cell");
_Static_assert(sizeof(((PharaohApplicationWindowResetState *)0)->pre_window_flags) == 4,
    "native flag bytes 0x00D3B494..0x00D3B497");

/* Aims each cell of state at storage. */
void pharaoh_application_window_startup_bind(
    PharaohApplicationWindowStartupState *state,
    PharaohApplicationWindowStartupStorage *storage);

typedef struct PharaohApplicationWindowStartupRequest {
    void *instance;
    int32_t settings_display_mode;
    PharaohTextSelection *window_title_selection;
    PharaohApplicationWindowProcedure window_procedure;
} PharaohApplicationWindowStartupRequest;

typedef struct PharaohApplicationWindowStartupOperations {
    void *user_data;
    const PharaohApplicationDirectoryOperations *directory_operations;
    const PharaohGraphicsStartupOperations *graphics_operations;
    const PharaohApplicationWindowOperations *window_operations;
    int32_t (*co_initialize)(void *user_data, void *reserved);
    PharaohVideoPlayer *(*allocate_video_player)(void *user_data,
                                                 uint32_t native_byte_count);
} PharaohApplicationWindowStartupOperations;

/* Original entry 0x004CF960. The WndProc is a typed C callback input; this
   owner contains no executable-address or Restore-frame dispatch. */
int32_t pharaoh_application_window_initialize(
    PharaohApplicationWindowStartupState *state,
    PharaohGraphicsStartupState *graphics,
    const PharaohApplicationWindowStartupRequest *request,
    const PharaohApplicationWindowStartupOperations *operations);

#endif
