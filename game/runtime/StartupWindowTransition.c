#include "runtime/StartupWindowTransition.h"

enum {
    StartupWindowFrontMenu = 0x00,
    StartupWindowTimedTransition = 0x04,
    StartupWindowBinkPlaying = 0x4a,
    StartupWindowLogo = 0x3c,
    StartupWindowCreditsVideo = 0x41,
    StartupWindowIntroVideo = 0x40,
    StartupWindowLogoVideo = 0x44,
    StartupWindowSmackerPlaying = 0x13,
    StartupVideoSystemFullscreen = 2,
    StartupVideoWidth = 500,
    StartupVideoHeight = 0x124,
    StartupCreditsWidth = 0x280,
    StartupCreditsHeight = 0x1e0,
    StartupVideoFlags = 1
};

static void InitializeDispatcherEntry(
    const StartupWindowTransitionContext *context)
{
    const StartupWindowInputState *const input = context->input;
    const StartupWindowDispatcherEntryState *const entry =
        context->entryState;

    *entry->firstEntryResult = 0;
    *entry->secondEntryResult = 0;
    *entry->thirdEntryResult = 0;
    *entry->fourthEntryResult = 0;
    *input->mouseXUi = input->mouseX;
    *input->mouseYUi = input->mouseY;

    if (*entry->inputMode == 2) {
        *entry->inputMode = 0;
        *entry->redrawRequested = 1;
    }
}

static void PlayCenteredStartupVideo(
    const StartupWindowTransitionContext *context,
    const char *filename, int32_t videoWidth, int32_t videoHeight,
    int32_t returnWindowId)
{
    SmackerWindowVideoState *const video = context->video;
    video->videoSystemState = StartupVideoSystemFullscreen;
    context->clearVideoBuffer(context->displayContext);
    (void)SmackerWindowVideoStart(video, filename,
        (context->screenWidth - videoWidth) / 2,
        (context->screenHeight - videoHeight) / 2,
        StartupVideoFlags, returnWindowId, context->videoOperations);
}

void StartupWindowTransitionDispatch(
    const StartupWindowTransitionContext *context)
{
    SmackerWindowVideoState *const video = context->video;
    InitializeDispatcherEntry(context);

    switch (video->graphicsRefreshState->currentWindowId) {
    case StartupWindowFrontMenu:
        FrontMenuHandleInput(context->frontMenuInput);
        return;
    case StartupWindowTimedTransition:
        TimedWindowTransitionDispatch(context->timedTransition);
        return;
    case StartupWindowLogoVideo:
        PlayCenteredStartupVideo(context, "smk\\logo.smk",
            StartupVideoWidth, StartupVideoHeight,
            StartupWindowIntroVideo);
        return;
    case StartupWindowIntroVideo:
        PlayCenteredStartupVideo(context, "smk\\intro.smk",
            StartupVideoWidth, StartupVideoHeight,
            StartupWindowCreditsVideo);
        return;
    case StartupWindowCreditsVideo:
        PlayCenteredStartupVideo(context, "smk\\credits.smk",
            StartupCreditsWidth, StartupCreditsHeight,
            StartupWindowLogo);
        return;
    case StartupWindowLogo:
        if (context->input->mouseRightWentUp == 0 &&
            context->input->mouseLeftWentUp == 0) {
            return;
        }
        video->graphicsRefreshState->currentWindowId =
            StartupWindowFrontMenu;
        *video->redrawRequested = 1;
        return;
    case StartupWindowSmackerPlaying:
        if (*context->videoDialogOverlayActive != 0) {
            context->dispatchVideoDialogInput(
                context->videoDialogInputUserData);
            return;
        }
        if (context->input->videoInputFlagA != 0 ||
            context->input->videoInputFlagB != 0) {
            SmackerWindowVideoStop(video,
                context->videoStopOperations);
        }
        return;
    case StartupWindowBinkPlaying:
        if (*context->videoDialogOverlayActive != 0) {
            context->dispatchVideoDialogInput(
                context->videoDialogInputUserData);
            return;
        }
        if (context->binkPlayer == NULL) {
            return;
        }
        if (context->input->mouseRightWentUp != 0 ||
            context->input->mouseLeftWentUp != 0) {
            (void)VideoPlayerEnd(context->binkPlayer,
                context->binkRuntime, context->binkBackend);
        }
        return;
    default:
        return;
    }
}
