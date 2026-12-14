#pragma once

#include "runtime/VideoPlayer.h"

typedef struct ApplicationShutdownOperations {
    void *userData;
    void (*releaseVideoPlayerStorage)(void *userData,
        VideoPlayer *player); /* 0x00561A2B */
    void (*coUninitialize)(void *userData); /* IAT 0x0056F314 */
    void (*reportNormalExit)(void *userData); /* 0x004CE6E0 */
} ApplicationShutdownOperations;

typedef struct ApplicationShutdownContext {
    VideoPlayer **videoPlayer; /* 0x006FDC54 */
    const VideoPlayerBackend *videoBackend;
    const ApplicationShutdownOperations *operations;
} ApplicationShutdownContext;

/* Original Pharaoh.exe entry 0x004CFF50. Closes Bink, frees its containing
   player allocation, uninitializes COM, then emits the normal-exit report. */
void ApplicationShutdownFinish(
    const ApplicationShutdownContext *context);
