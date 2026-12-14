#pragma once

#include "runtime/ApplicationDisplayStartup.h"
#include "runtime/ApplicationStartup.h"
#include "runtime/ApplicationWindow.h"
#include "runtime/VideoPlayer.h"
#include "runtime/RandomGenerator.h"

#include <stddef.h>

enum {
    ApplicationWindowResetFlagCount = 4,
    ApplicationWindowResetWordCount = 4,
    ApplicationVideoPlayerNativeBytes = 0x1c
};

typedef RandomGeneratorValues ApplicationRandomGeneratorState;

typedef struct ApplicationWindowResetState {
    /* These slots retain the native widths/order; their wider game meanings
       have not been established from the current type export. */
    uint8_t preWindowFlags[ApplicationWindowResetFlagCount];
    uint8_t preWindowStatus;
    int32_t preWindowWords[ApplicationWindowResetWordCount];
} ApplicationWindowResetState;

/* The host's storage of the values the window startup initializes. */
typedef struct ApplicationWindowStartupStorage {
    ApplicationDirectoryState directory;
    char directoryPath[ApplicationDirectoryBytes];
    uint32_t runtimeErrno;
    ApplicationWindowState window;
    InitialWindowGeometryContext geometry;
    ApplicationRandomGeneratorState randomGenerator;
    ApplicationWindowResetState resetState;
    VideoPlayer *videoPlayer;
} ApplicationWindowStartupStorage;

/* The cells 0x004CF960 writes, each aimed at the host's storage. */
typedef struct ApplicationWindowStartupState {
    ApplicationDirectoryState *directory; /* path 0x00E36B94 */
    /* window handle E39140, module handle E39144, cursors E39090..E390D8 */
    ApplicationWindowState *window;
    InitialWindowGeometryContext *geometry; /* C-only copy [scratch] */
    ApplicationRandomGeneratorState *randomGenerator; /* 0x00D3B364 */
    /* flags D3B494..D3B497, status E38E4C, words D3B518/D3B508/D3B510/E38E14 */
    ApplicationWindowResetState *resetState;
    VideoPlayer **videoPlayer; /* 0x006FDC54 */
} ApplicationWindowStartupState;

/* The native seeds 0x00D3B37C..0x00D3B384 lie at the end of the generator
   values 0x00D3B364. */
_Static_assert(offsetof(ApplicationRandomGeneratorState, seed3) == 0x18,
    "native seed 3 cell");
_Static_assert(offsetof(ApplicationRandomGeneratorState, seed2) == 0x1C,
    "native seed 2 cell");
_Static_assert(offsetof(ApplicationRandomGeneratorState, seed1) == 0x20,
    "native seed 1 cell");
_Static_assert(sizeof(((ApplicationWindowResetState *)0)->preWindowFlags) == 4,
    "native flag bytes 0x00D3B494..0x00D3B497");

/* Aims each cell of state at storage. */
void ApplicationWindowStartupBind(
    ApplicationWindowStartupState *state,
    ApplicationWindowStartupStorage *storage);

typedef struct ApplicationWindowStartupRequest {
    void *instance;
    int32_t settingsDisplayMode;
    TextSelection *windowTitleSelection;
    ApplicationWindowProcedure windowProcedure;
} ApplicationWindowStartupRequest;

typedef struct ApplicationWindowStartupOperations {
    void *userData;
    const ApplicationDirectoryOperations *directoryOperations;
    const GraphicsStartupOperations *graphicsOperations;
    const ApplicationWindowOperations *windowOperations;
    int32_t (*coInitialize)(void *userData, void *reserved);
    VideoPlayer *(*allocateVideoPlayer)(void *userData,
                                                 uint32_t nativeByteCount);
} ApplicationWindowStartupOperations;

/* Original entry 0x004CF960. The WndProc is a typed C callback input; this
   owner contains no executable-address or Restore-frame dispatch. */
int32_t ApplicationWindowInitialize(
    ApplicationWindowStartupState *state,
    GraphicsStartupState *graphics,
    const ApplicationWindowStartupRequest *request,
    const ApplicationWindowStartupOperations *operations);
