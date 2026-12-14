#include "runtime/ApplicationWindowStartup.h"

#include "ApplicationIdentity.h"
#include "runtime/TextLoading.h"

static const char startupDebugStatus[] = "Debug and status report on ";

enum {
    ApplicationRandomSeed1 = 0x54657687,
    ApplicationRandomSeed2 = 0x72641663,
    ApplicationRandomSeed3 = 0x34518632
};

enum {
    ApplicationWindowTitleTextGroup = 9,
    ApplicationWindowTitleTextEntry = 0
};

static void ResetPreWindowState(
    ApplicationWindowStartupState *state)
{
    uint32_t index;
    for (index = 0;
         index < ApplicationWindowResetFlagCount;
         ++index) {
        state->resetState->preWindowFlags[index] = 0;
    }
    state->resetState->preWindowStatus = 0;
    for (index = 0;
         index < ApplicationWindowResetWordCount;
         ++index) {
        state->resetState->preWindowWords[index] = 0;
    }
}

void ApplicationWindowStartupBind(
    ApplicationWindowStartupState *state,
    ApplicationWindowStartupStorage *storage)
{
    storage->directory.path = storage->directoryPath;
    storage->directory.runtimeErrno = &storage->runtimeErrno;
    state->directory = &storage->directory;
    state->window = &storage->window;
    state->geometry = &storage->geometry;
    state->randomGenerator = &storage->randomGenerator;
    state->resetState = &storage->resetState;
    state->videoPlayer = &storage->videoPlayer;
}

int32_t ApplicationWindowInitialize(
    ApplicationWindowStartupState *state,
    GraphicsStartupState *graphics,
    const ApplicationWindowStartupRequest *request,
    const ApplicationWindowStartupOperations *operations)
{
    ApplicationDisplayStartupContext displayStartup;
    ApplicationWindowRequest windowRequest;
    VideoPlayer *videoPlayer;

    ApplicationCaptureCurrentDirectory(state->directory,
        operations->directoryOperations);
    state->randomGenerator->seed1 = ApplicationRandomSeed1;
    state->randomGenerator->seed2 = ApplicationRandomSeed2;
    state->randomGenerator->seed3 = ApplicationRandomSeed3;
    ResetPreWindowState(state);
    graphics->modeStatusByte = UINT8_C(1);

    displayStartup.graphics = graphics;
    displayStartup.graphicsOperations = operations->graphicsOperations;
    ApplicationDisplayPrepare(&displayStartup,
        request->settingsDisplayMode);
    *state->geometry = displayStartup.geometry;

    operations->graphicsOperations->reportStatus(
        operations->graphicsOperations->userData, startupDebugStatus,
        0, 0);
    (void)operations->coInitialize(operations->userData, NULL);
    /* The native selects its title text here; the clean host captions the
       window with its own identity instead, so only the selection remains. */
    TextSelect(request->windowTitleSelection,
        ApplicationWindowTitleTextGroup, ApplicationWindowTitleTextEntry);
    windowRequest.instance = request->instance;
    windowRequest.windowTitle = CleanWindowTitleAnsi;
    windowRequest.windowProcedure = request->windowProcedure;
    if (ApplicationWindowCreate(state->window, &windowRequest,
            operations->windowOperations) == 0) {
        return 0;
    }

    graphics->mainWindow = state->window->window;
    graphics->primarySurface = NULL;
    graphics->backBufferSurface = NULL;
    graphics->directDrawDevice = NULL;
    graphics->graphicsClipper = NULL;

    videoPlayer = operations->allocateVideoPlayer(operations->userData,
        ApplicationVideoPlayerNativeBytes);
    if (videoPlayer == NULL) {
        *state->videoPlayer = NULL;
    } else {
        VideoPlayerInitialize(videoPlayer, state->window->window);
        *state->videoPlayer = videoPlayer;
    }

    return ApplicationDisplayBeginSession(&displayStartup);
}
