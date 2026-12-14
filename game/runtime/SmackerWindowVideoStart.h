#pragma once

#include <stdint.h>

#include "runtime/GraphicsRefresh.h"

enum { SmackerPathCapacity = 64 };

/* The DirectDraw lock description the native keeps at 0x00F540A8
   (DDSURFACEDESC, 108 bytes). */
typedef struct SmackerSurfaceDescription {
    uint32_t sizeBytes;
    uint32_t flags;
    uint32_t height;
    uint32_t width;
    int32_t pitch;
    uint32_t backBufferCount;
    uint32_t refreshRate;
    uint32_t alphaBitDepth;
    uint32_t reserved20;
    void *surfacePixels;
    uint8_t colorKeysAndFormat[0x6c - 0x28];
} SmackerSurfaceDescription;

/* The leading fields of the movie handle that SmackOpen returns. */
typedef struct SmackerMovieHeader {
    uint32_t version;
    uint32_t width;
    uint32_t height;
    uint32_t frames;
    uint8_t reserved10[0x374 - 0x10];
    uint32_t frameNumber; /* the frame being decoded */
} SmackerMovieHeader;

typedef struct SmackerWindowVideoState {
    int32_t videoSystemState; /* 0x00F54118 */
    int32_t playbackActive; /* 0x00F54054 */
    int32_t returnWindowId; /* 0x00F53FFC, the native reads its low byte */
    int32_t soundBindingInitialized;
    void *audioDriver;
    uint32_t displaySurfaceFormat;
    uint8_t movieAudioSetting;
    uint32_t surfaceBufferMode;
    int32_t movieX;
    int32_t movieY;
    int32_t movieFlags;
    int32_t resourcePathPrepared; /* 0x00F5404C */
    void *movieHandle; /* 0x00F54114 */
    char moviePath[SmackerPathCapacity]; /* 0x00F5400C */
    uint8_t *redrawRequested; /* 0x00E38DCA */
    GraphicsRefreshState *graphicsRefreshState;
    const GraphicsRefreshOperations *graphicsRefreshOperations;
    void *const *frontSurface; /* 0x00E39178, the primary surface */
    void *const *backSurface; /* 0x00E39174, the back buffer */
    SmackerSurfaceDescription *lockDescription; /* 0x00F540A8 */
} SmackerWindowVideoState;

/* DirectDraw surface methods take the surface object as their first
   argument, as the native vtable calls do. */
typedef struct SmackerVideoDrawOperations {
    void *userData;
    int32_t (*waitForMovie)(void *userData,
        void *movie); /* SmackWait, IAT 0x0056F320 */
    int32_t (*lockSurface)(void *userData, void *surface, void *rect,
        SmackerSurfaceDescription *description, uint32_t flags,
        void *event); /* IDirectDrawSurface::Lock, vtable slot 25 */
    int32_t (*restoreSurface)(void *userData,
        void *surface); /* IDirectDrawSurface::Restore, vtable slot 27 */
    int32_t (*convertSurfaceError)(void *userData,
        int32_t result); /* 0x00427510 */
    void (*reportStatus)(void *userData, const char *message,
        const char *detail, int32_t value); /* 0x004CE6E0 */
    void (*smackToBuffer)(void *userData, void *movie, int32_t x,
        int32_t y, int32_t destinationPitch, uint32_t movieHeight,
        void *surfacePixels,
        uint32_t surfaceBufferMode); /* SmackToBuffer, IAT 0x0056F31C */
    void (*smackDoFrame)(void *userData,
        void *movie); /* SmackDoFrame, IAT 0x0056F330 */
    int32_t (*unlockSurface)(void *userData, void *surface,
        void *surfacePixels); /* IDirectDrawSurface::Unlock, vtable slot 32 */
    void (*smackNextFrame)(void *userData,
        void *movie); /* SmackNextFrame, IAT 0x0056F334 */
    void (*closeMovie)(void *userData,
        void *movie); /* SmackClose, IAT 0x0056F32C */
    void (*closeMediaResources)(void *userData); /* 0x004CE2D0 */
    int32_t (*availableMemory)(void *userData); /* 0x004CFF20 */
} SmackerVideoDrawOperations;

typedef struct SmackerMovieOpenOperations {
    void *userData;
    void (*bindSoundToMiles)(void *userData,
        void *audioDriver); /* SmackSoundUseMSS, IAT 0x0056F324 */
    void (*reportStatus)(void *userData, const char *message,
        const char *detail, int32_t value); /* 0x004CE6E0 */
    void (*makeGameMediaPath)(void *userData, const char *filename,
        char *path, uint32_t pathCapacity); /* 0x004CBEA0 */
    int32_t (*probeMediaPath)(void *userData,
        const char *path); /* 0x004CE450 */
    void (*resolveMediaPath)(void *userData, char *path,
        uint32_t pathCapacity); /* 0x004CE100 */
    void *(*openMovie)(void *userData, const char *path,
        uint32_t soundFlags,
        uint32_t firstFrame); /* SmackOpen, IAT 0x0056F328 */
    void (*closeMediaResources)(void *userData); /* 0x004CE2D0 */
    int32_t (*availableMemory)(void *userData); /* 0x004CFF20 */
    const SmackerVideoDrawOperations *videoDrawOperations;
} SmackerMovieOpenOperations;

typedef struct SmackerWindowVideoStopOperations {
    void *userData;
    void (*resolveMediaPath)(void *userData, char *path,
        uint32_t pathCapacity); /* 0x004CE100 */
    void (*closeMovie)(void *userData, void *movie); /* SmackClose, IAT 0x0056F32C */
    void (*closeMediaResources)(void *userData); /* 0x004CE2D0 */
    void (*reportUserStop)(void *userData, const char *path); /* 0x004CE6E0 */
    int32_t (*availableMemory)(void *userData); /* 0x004CFF20 */
    void (*reportMemoryAfterStop)(void *userData, int32_t value); /* 0x004CE6E0 */
} SmackerWindowVideoStopOperations;

/* Typed translation of 0x00538DC0, directly composing the clean 0x00538E30
   owner and retaining the EXE's return-window and status rules. */
int32_t SmackerWindowVideoStart(
    SmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags, int32_t returnWindowId,
    const SmackerMovieOpenOperations *operations);

/* Typed translation of 0x00538E30. File/media and Smacker APIs are explicit
   runtime operations; sound preparation, refresh, and playback state order
   remain in C. */
int32_t SmackerMovieOpen(
    SmackerWindowVideoState *state, const char *filename,
    int32_t x, int32_t y, int32_t flags,
    const SmackerMovieOpenOperations *operations);

/* Typed translation of 0x00538FA0. DirectDraw and SmackW32 calls are typed
   operations; surface-loss policy, frame progression and natural completion
   remain in C. */
int32_t SmackerVideoDraw(
    SmackerWindowVideoState *state,
    const SmackerVideoDrawOperations *operations);

/* Typed translation of 0x00539220, which completes playback and restores
   the requested return window. */
void SmackerWindowVideoEnd(SmackerWindowVideoState *state);

/* Typed translation of 0x00539170. Performs stop side effects in native
   order and then applies the shared video-end state transition. */
void SmackerWindowVideoStop(
    SmackerWindowVideoState *state,
    const SmackerWindowVideoStopOperations *operations);
