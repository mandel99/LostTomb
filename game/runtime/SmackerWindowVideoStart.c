#include "runtime/SmackerWindowVideoStart.h"
#include "runtime/PlatformMeasureSpeed.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    SmackerWindowPlaying = 0x13,
    SmackerVideoSystemModeFullscreen = 2,
    SmackerSoundFlag = 0x2000,
    SmackerSpecialSoundReturnWindowA = 0x41,
    SmackerSpecialSoundReturnWindowB = 0x3c,
    SmackerSurfaceFormat565 = 0x565,
    SmackerSurfaceMode565 = 0xc0000000u,
    SmackerSurfaceModeOther = 0x80000000u
};
static const uint32_t smackerOpenFrameLimit = UINT32_MAX;
static const uint32_t smackerSurfaceLostHresult = UINT32_C(0x887601c2);
static const uint32_t smackerLockWait = 1; /* DDLOCK_WAIT */

/* Status texts 0x005F9014, 0x005F8FFC, 0x005F902C, 0x005F8FE4, 0x00576364. */
static const char smackerStarting[] = "OK :SMK starting smack ";
static const char smackerOpenFailed[] = "ERR:SMK Could not open ";
static const char smackerNaturalEnd[] = "OK :SMK natural end of ";
static const char smackerMemoryAfter[] = "MEM:Max alloc after = ";
static const char smackerLockFailed[] =
    "ERR:SMK releasing write_to_primary, surface lock error:";

_Static_assert(sizeof(SmackerSurfaceDescription) == 0x6c,
    "Smacker frame lock scratch buffer is 108 bytes");
_Static_assert(offsetof(SmackerSurfaceDescription, pitch) == 0x10 &&
    offsetof(SmackerSurfaceDescription, surfacePixels) == 0x24,
    "DDSURFACEDESC pitch and surface pointer");
_Static_assert(offsetof(SmackerMovieHeader, height) == 0x08 &&
    offsetof(SmackerMovieHeader, frames) == 0x0c &&
    offsetof(SmackerMovieHeader, frameNumber) == 0x374,
    "Smacker handle height, frame count and frame number");

static int32_t SmackerNativeIntegerIncrement(int32_t value)
{
    const uint32_t incrementedBits = (uint32_t)value + UINT32_C(1);
    int32_t nativeValue;
    memcpy(&nativeValue, &incrementedBits, sizeof(nativeValue));
    return nativeValue;
}

/* SmackToBuffer and SmackDoFrame into the locked surface, then Unlock; the
   native reloads the surface cell for the Unlock (0x00539081, 0x005390E0). */
static void SmackerDecodeInto(SmackerWindowVideoState *state,
    const SmackerVideoDrawOperations *operations,
    void *const *surface)
{
    const SmackerSurfaceDescription *const description =
        state->lockDescription;
    operations->smackToBuffer(operations->userData, state->movieHandle,
        state->movieX, state->movieY, description->pitch,
        ((const SmackerMovieHeader *)state->movieHandle)->height,
        description->surfacePixels, state->surfaceBufferMode);
    operations->smackDoFrame(operations->userData, state->movieHandle);
    (void)operations->unlockSurface(operations->userData, *surface,
        state->lockDescription->surfacePixels);
}

int32_t SmackerVideoDraw(
    SmackerWindowVideoState *state,
    const SmackerVideoDrawOperations *operations)
{
    int32_t lockResult;
    if (state->playbackActive == 0) {
        return 0;
    }
    if (operations->waitForMovie(operations->userData,
            state->movieHandle) != 0) {
        return 0;
    }
    memset(state->lockDescription, 0, sizeof(*state->lockDescription));
    state->lockDescription->sizeBytes =
        (uint32_t)sizeof(*state->lockDescription);
    if (state->graphicsRefreshState->smackerUsesFrontSurface != 0) {
        lockResult = operations->lockSurface(operations->userData,
            *state->frontSurface, NULL, state->lockDescription,
            smackerLockWait, NULL);
        if ((uint32_t)lockResult == smackerSurfaceLostHresult) {
            /* The native retries while Restore returns DD_OK. */
            while (operations->restoreSurface(operations->userData,
                    *state->frontSurface) == 0) {
            }
        } else if (lockResult != 0) {
            operations->reportStatus(operations->userData,
                smackerLockFailed, NULL,
                SmackerNativeIntegerIncrement(
                    operations->convertSurfaceError(operations->userData,
                        lockResult)));
            state->graphicsRefreshState->smackerUsesFrontSurface = 0;
        } else {
            SmackerDecodeInto(state, operations, state->frontSurface);
        }
    } else if (operations->lockSurface(operations->userData,
            *state->backSurface, NULL, state->lockDescription,
            smackerLockWait, NULL) == 0) {
        SmackerDecodeInto(state, operations, state->backSurface);
    }
    {
        const SmackerMovieHeader *const movie = state->movieHandle;
        if (movie->frameNumber < movie->frames - UINT32_C(1)) {
            operations->smackNextFrame(operations->userData,
                state->movieHandle);
            return 1;
        }
    }
    if (state->movieHandle != NULL) {
        operations->closeMovie(operations->userData, state->movieHandle);
        state->movieHandle = NULL;
    }
    operations->closeMediaResources(operations->userData);
    operations->reportStatus(operations->userData, smackerNaturalEnd,
        state->moviePath, 0);
    operations->reportStatus(operations->userData, smackerMemoryAfter,
        NULL, SmackerNativeIntegerIncrement(
            operations->availableMemory(operations->userData)));
    SmackerWindowVideoEnd(state);
    return 1;
}

int32_t SmackerMovieOpen(
    SmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags,
    const SmackerMovieOpenOperations *operations)
{
    uint32_t soundFlags = 0;
    state->playbackActive = 0;
    state->graphicsRefreshState->smackerVideoPlaying = 0;
    if (state->soundBindingInitialized == 0) {
        operations->bindSoundToMiles(operations->userData,
            state->audioDriver);
        state->soundBindingInitialized = 1;
    }
    operations->reportStatus(operations->userData, smackerStarting,
        filename, 0);
    state->movieX = x;
    state->movieY = y;
    state->surfaceBufferMode = state->displaySurfaceFormat ==
        SmackerSurfaceFormat565 ? SmackerSurfaceMode565 :
        SmackerSurfaceModeOther;
    state->movieHandle = NULL;
    state->movieFlags = flags;
    operations->makeGameMediaPath(operations->userData, filename,
        state->moviePath, SmackerPathCapacity);
    state->resourcePathPrepared = operations->probeMediaPath(
        operations->userData, state->moviePath);
    if (state->resourcePathPrepared == 0) {
        operations->resolveMediaPath(operations->userData,
            state->moviePath, SmackerPathCapacity);
    }
    if (state->audioDriver != NULL &&
        ((state->returnWindowId == SmackerSpecialSoundReturnWindowA ||
            state->returnWindowId == SmackerSpecialSoundReturnWindowB) ||
            state->movieAudioSetting != 0)) {
        soundFlags = SmackerSoundFlag;
    }
    state->movieHandle = operations->openMovie(operations->userData,
        state->moviePath, soundFlags, smackerOpenFrameLimit);
    if (state->movieHandle == NULL) {
        operations->closeMediaResources(operations->userData);
        operations->reportStatus(operations->userData,
            smackerOpenFailed, state->moviePath, 0);
        operations->reportStatus(operations->userData,
            smackerMemoryAfter, NULL, SmackerNativeIntegerIncrement(
                operations->availableMemory(operations->userData)));
        return 0;
    }
    ActorWalkingNoOperation();
    ActorWalkingNoOperation();
    GraphicsRefreshScreen(state->graphicsRefreshState,
        state->graphicsRefreshOperations, 1);
    state->playbackActive = 1;
    state->graphicsRefreshState->smackerVideoPlaying = 1;
    (void)SmackerVideoDraw(state,
        operations->videoDrawOperations);
    operations->closeMediaResources(operations->userData);
    return 1;
}

int32_t SmackerWindowVideoStart(
    SmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags, int32_t returnWindowId,
    const SmackerMovieOpenOperations *operations)
{
    if (state->videoSystemState == 0) {
        return 0;
    }

    state->returnWindowId = returnWindowId;
    if (SmackerMovieOpen(state, filename, x, y, flags,
            operations) == 0) {
        state->graphicsRefreshState->currentWindowId =
            (uint8_t)returnWindowId;
        if (state->videoSystemState ==
                SmackerVideoSystemModeFullscreen) {
            *state->redrawRequested = 1;
        }
        return 0;
    }

    state->graphicsRefreshState->currentWindowId =
        SmackerWindowPlaying;
    return 1;
}

void SmackerWindowVideoEnd(SmackerWindowVideoState *state)
{
    state->graphicsRefreshState->currentWindowId =
        (uint8_t)state->returnWindowId;
    state->playbackActive = 0;
    state->graphicsRefreshState->smackerVideoPlaying = 0;
    if (state->videoSystemState ==
            SmackerVideoSystemModeFullscreen) {
        *state->redrawRequested = 1;
    }
    state->videoSystemState = 0;
}

void SmackerWindowVideoStop(
    SmackerWindowVideoState *state,
    const SmackerWindowVideoStopOperations *operations)
{
    if (state->playbackActive != 0) {
        if (state->resourcePathPrepared == 0) {
            operations->resolveMediaPath(operations->userData,
                state->moviePath, SmackerPathCapacity);
        }

        if (state->movieHandle != NULL) {
            operations->closeMovie(operations->userData,
                state->movieHandle);
            state->movieHandle = NULL;
        }

        operations->closeMediaResources(operations->userData);
        operations->reportUserStop(operations->userData,
            state->moviePath);
        operations->reportMemoryAfterStop(operations->userData,
            SmackerNativeIntegerIncrement(
                operations->availableMemory(operations->userData)));
        SmackerWindowVideoEnd(state);
    }
}
