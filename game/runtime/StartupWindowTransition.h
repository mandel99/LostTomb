#pragma once

#include "runtime/SmackerWindowVideoStart.h"
#include "runtime/TimedWindowTransition.h"
#include "runtime/VideoPlayer.h"
#include "ui/FrontMenuInput.h"

#include <stdint.h>

typedef struct StartupWindowInputState {
    int32_t mouseX;
    int32_t mouseY;
    int32_t *mouseXUi;
    int32_t *mouseYUi;
    uint8_t mouseRightWentUp;
    uint8_t mouseLeftWentUp;
    /* Native video-window inputs are observed as two byte tests; their wider
       input meanings are not established by the current evidence. */
    uint8_t videoInputFlagA;
    uint8_t videoInputFlagB;
} StartupWindowInputState;

typedef struct StartupWindowDispatcherEntryState {
    /* The native entry clears four independent DWORDs; their individual
       gameplay meanings have not been established. */
    int32_t *firstEntryResult;
    int32_t *secondEntryResult;
    int32_t *thirdEntryResult;
    int32_t *fourthEntryResult;
    int32_t *inputMode;
    uint8_t *redrawRequested;
} StartupWindowDispatcherEntryState;

typedef struct StartupWindowTransitionContext {
    SmackerWindowVideoState *video;
    const StartupWindowInputState *input;
    const StartupWindowDispatcherEntryState *entryState;
    FrontMenuInputContext *frontMenuInput;
    const TimedWindowTransitionContext *timedTransition;
    VideoPlayer *binkPlayer;
    VideoRuntimeState *binkRuntime;
    const VideoPlayerBackend *binkBackend;
    int32_t screenWidth;
    int32_t screenHeight;
    void *displayContext;
    void (*clearVideoBuffer)(void *displayContext);
    const SmackerMovieOpenOperations *videoOperations;
    const SmackerWindowVideoStopOperations *videoStopOperations;
    const int32_t *videoDialogOverlayActive;
    void *videoDialogInputUserData;
    void (*dispatchVideoDialogInput)(void *userData);
} StartupWindowTransitionContext;

/* Implements the shared entry prologue, window-zero front-menu input branch,
   and startup-video/logo branches of native 0x004D8310. Other window IDs
   remain with its full owner. */
void StartupWindowTransitionDispatch(
    const StartupWindowTransitionContext *context);
