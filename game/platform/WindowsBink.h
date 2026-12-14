#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "runtime/VideoPlayer.h"
#include "runtime/VideoBlit.h"
#include "runtime/StatusLogFormat.h"

typedef struct WindowsBink {
    HMODULE module;
    void *(WINAPI *open)(const char *filename, uint32_t flags);
    void (WINAPI *close)(void *movie);
    void (WINAPI *bufferClose)(void *buffer);
    void (WINAPI *doFrame)(void *movie);
    void (WINAPI *nextFrame)(void *movie);
    void (WINAPI *service)(void *movie);
    int32_t (WINAPI *wait)(void *movie);
    const char *(WINAPI *getError)(void);
    int32_t (WINAPI *setSoundSystem)(FARPROC openMiles, uint32_t device);
    uint32_t (WINAPI *surfaceType)(void *surface);
    int32_t (WINAPI *copyToBuffer)(void *movie, void *destination,
                                     int32_t pitch, uint32_t height,
                                     int32_t x, int32_t y, uint32_t surfaceType);
    FARPROC openMiles;
    void *presentationSurface; /* complete logical frame, including black margins */
    uint32_t presentationWidth, presentationHeight;
    uint32_t diagnosticFrameLimit,diagnosticPresented,diagnosticSkipSent;
    uint32_t diagnosticMarginNonblack,diagnosticMovieNonblack,diagnosticPixelsChecked;
} WindowsBink;

/* The native blit 0x00413470 writes the movie into its own surface at the
   movie offset; the host then presents that rectangle into the window. */
typedef struct WindowsVideoBlit {
    VideoBlitContext context;
    VideoBlitOperations operations;
    VideoSurfaceDesc surfaceDesc;
    GraphicsWindowRect movieOrigin; /* zero: the surface's own origin */
    void *movieSurface;
    uint32_t movieSurfaceWidth, movieSurfaceHeight;
    uint32_t writeToPrimary;
    WindowsBink *backend;
    void *primarySurface;
    GraphicsWindowRect *screenBounds;
    void *screenBoundsUserData;
    int32_t (*refreshScreenBounds)(void *userData,
        GraphicsWindowRect *screenBounds);
    StatusLogFormatState *statusState;
    const StatusLogFormatOperations *statusOperations;
} WindowsVideoBlit;

int32_t WindowsBinkOpenLibrary(WindowsBink *backend);
void WindowsBinkCloseLibrary(WindowsBink *backend);
void WindowsBinkBindVideoOperations(
    WindowsBink *backend, VideoPlayerBackend *player,
    VideoLoopOperations *loop, VideoOpenOperations *open,
    WindowsVideoBlit *blit);
