#include "runtime/VideoPlayer.h"

#include <stddef.h>
#include <stdio.h>

_Static_assert(offsetof(VideoPlayer, stopped) == 4,
    "native video player stopped flag offset");
_Static_assert(offsetof(VideoPlayer, window) == 8,
    "native video player window offset");
_Static_assert(sizeof(void *) != 4 ||
    (offsetof(VideoPlayer, buffer) == 12 &&
     offsetof(VideoPlayer, movie) == 16 &&
     sizeof(VideoPlayer) == 28),
    "video player retains the native 32-bit object layout");
_Static_assert(offsetof(BinkMovieHeader, frameCount) == 0x10 &&
    offsetof(BinkMovieHeader, frameNumber) == 0x14,
    "Bink frame counters match the offsets read by the native loop");
_Static_assert(sizeof(void *) != 4 || sizeof(VideoMessage) == 28,
    "video message retains the 32-bit Win32 MSG field layout");

static const char videoBinkErrorPrefix[] = "ERR: Bink error: ";
static const char videoMovieFilenameFormat[] = "%s";
static const char videoMovieDrivePathFormat[] = "%c:\\%s";

static void ChangeVideoDisplayMode(
    VideoRuntimeState *state,
    const VideoLoopOperations *operations,
    uint32_t mode)
{
    *state->displayTransitionActive = UINT32_C(1);
    operations->releaseDisplayDevice(operations->userData, 1);
    operations->setDisplayMode(operations->userData, mode);
    operations->resetVideoBuffers(operations->userData);
    operations->redrawBackground(operations->userData);
    (void)operations->initializeDisplayDevice(operations->userData);
    *state->displayTransitionActive = UINT32_C(0);
    operations->updateDisplayConfirmation(operations->userData);
    *state->redrawRequested = UINT8_C(1);
}

void VideoPlayerInitialize(VideoPlayer *player,
                                     void *window)
{
    player->window = window;
    player->stopped = UINT8_C(1);
    player->movie = NULL;
    player->buffer = NULL;
}

void VideoPlayerClose(VideoPlayer *player,
                                const VideoPlayerBackend *backend)
{
    if (player->movie != NULL) {
        backend->closeMovie(backend->userData, player->movie);
        player->movie = NULL;
    }

    if (player->buffer != NULL) {
        backend->closeBuffer(backend->userData, player->buffer);
        player->buffer = NULL;
    }
}

uint8_t VideoPlayerEnd(VideoPlayer *player,
                                 VideoRuntimeState *state,
                                 const VideoPlayerBackend *backend)
{
    *state->displayMode = (uint8_t)player->savedMode;
    player->stopped = UINT8_C(1);
    *state->redrawRequested = UINT8_C(1);

    if (player->movie != NULL) {
        backend->closeMovie(backend->userData, player->movie);
        player->movie = NULL;
    }

    if (player->buffer != NULL) {
        backend->closeBuffer(backend->userData, player->buffer);
        player->buffer = NULL;
    }

    return UINT8_C(1);
}

void VideoPlayerPlayLoop(VideoPlayer *player,
                                    VideoRuntimeState *state,
                                    const VideoLoopOperations *operations)
{
    if (state->videoSystemActive == 0) {
        return;
    }

    operations->clearSurfaces(operations->userData);
    const uint32_t previousMode = state->previousDisplayMode;
    const int32_t switchMode = state->switchDisplayMode != 0;
    if (switchMode != 0) {
        ChangeVideoDisplayMode(state, operations, 1);
    }

    const BinkMovieHeader *movie =
        (const BinkMovieHeader *)player->movie;
    player->x = (int32_t)((state->screenWidth - movie->width) >> 1);
    player->y = (int32_t)((state->screenHeight - movie->height) >> 1);
    operations->showCursor(operations->userData, 0);

    int32_t stoppedByInput = 0;
    while (stoppedByInput == 0 &&
           movie->frameNumber < movie->frameCount) {
        (void)operations->tick(operations->userData);
        operations->binkDoFrame(operations->binkUserData, player->movie);
        operations->binkNextFrame(operations->binkUserData, player->movie);
        operations->blitMovie(operations->blitUserData, player);

        int32_t waitForFrame;
        do {
            const char *error =
                operations->binkLastError(operations->binkUserData);
            if (error[0] != '\0') {
                operations->reportBinkError(operations->userData,
                    videoBinkErrorPrefix, error, 0);
            }

            VideoMessage message;
            while (operations->peekRemoveMessage(operations->userData,
                       &message) != 0) {
                if (message.messageId == VideoMessageKeyDown ||
                    message.messageId == VideoMessageSystemKeyDown ||
                    message.messageId == VideoMessageLeftButtonDown) {
                    (void)VideoPlayerEnd(player, state,
                        operations->playerBackend);
                    if (switchMode != 0) {
                        ChangeVideoDisplayMode(state, operations,
                            previousMode);
                    }
                    stoppedByInput = 1;
                    break;
                }

                operations->translateMessage(operations->userData,
                    &message);
                operations->dispatchMessage(operations->userData,
                    &message);
                operations->binkService(operations->binkUserData,
                    player->movie);
            }

            if (stoppedByInput != 0) {
                break;
            }

            operations->binkService(operations->binkUserData, player->movie);
            waitForFrame = operations->binkWait(operations->binkUserData,
                player->movie);
        } while (waitForFrame != 0);
    }

    if (stoppedByInput == 0) {
        (void)VideoPlayerEnd(player, state,
            operations->playerBackend);
        if (switchMode != 0) {
            ChangeVideoDisplayMode(state, operations, previousMode);
        }
    }

    operations->showCursor(operations->userData, 1);
}

uint8_t VideoPlayerPlay(VideoPlayer *player,
                                 VideoRuntimeState *state,
                                 const char *filename, int32_t x, int32_t y,
                                 const VideoOpenOperations *operations)
{
    char moviePath[100];

    if (player->movie != NULL) {
        operations->loopOperations->playerBackend->closeMovie(
            operations->loopOperations->playerBackend->userData,
            player->movie);
    }

    if (*operations->soundDevice != NULL) {
        DigitalSoundStreamClose(operations->soundManager,
            VideoStreamMusic, operations->soundOperations);
        DigitalSoundStreamClose(operations->soundManager,
            VideoStreamCity, operations->soundOperations);
        DigitalSoundStreamClose(operations->soundManager,
            VideoStreamSpeech, operations->soundOperations);
        (void)operations->setSoundSystem(operations->binkUserData,
            *operations->openMiles, (*operations->soundDevice)->waveDevice);
    }

    (void)snprintf(moviePath, sizeof(moviePath),
        videoMovieFilenameFormat, filename);
    MovieProbeFile *probe = operations->openProbeFile(
        operations->userData, moviePath, operations->probeMode);
    if (probe == NULL) {
        (void)snprintf(moviePath, sizeof(moviePath),
            videoMovieDrivePathFormat, (int)state->movieDriveLetter,
            filename);
    } else {
        (void)operations->closeProbeFile(operations->userData, probe);
    }

    player->movie = operations->binkOpen(operations->binkUserData, moviePath, 0);
    if (player->movie == NULL) {
        operations->outputDebugString(operations->userData,
            operations->openError);
        return UINT8_C(0);
    }

    player->savedMode = *state->displayMode;
    *state->displayMode = UINT8_C(0x4a);
    player->stopped = UINT8_C(0);
    *state->redrawRequested = UINT8_C(0);
    player->x = x;
    player->y = y;
    VideoPlayerPlayLoop(player, state, operations->loopOperations);
    return UINT8_C(1);
}

