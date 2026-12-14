#pragma once

#include <stddef.h>
#include <stdint.h>
#include "runtime/GraphicsStartup.h"
#include "runtime/VideoPlayer.h"

/* The 0x6C-byte DirectDraw surface description the blit locks with. */
typedef struct VideoSurfaceDesc {
    uint32_t size;
    uint32_t flags;
    uint32_t height;
    uint32_t width;
    int32_t pitch;              /* +0x10 */
    uint32_t reserved14[4];
    void *surface;              /* +0x24 */
    uint32_t reserved28[11];
    uint32_t rgbBitCount;     /* +0x54, ddpfPixelFormat.dwRGBBitCount */
    uint32_t reserved58[5];
} VideoSurfaceDesc;

_Static_assert(offsetof(VideoSurfaceDesc, rgbBitCount) == 0x54,
    "DirectDraw pixel format bit count");
_Static_assert(sizeof(VideoSurfaceDesc) == 0x6c,
    "DirectDraw surface description size");

typedef struct VideoBlitOperations {
    void *userData;
    /* IDirectDrawSurface::Lock, vtable slot 0x64. */
    int32_t (*lock)(void *surface, const void *rect,
        VideoSurfaceDesc *desc, uint32_t flags, void *event);
    /* IDirectDrawSurface::Restore, vtable slot 0x6C. */
    int32_t (*restore)(void *surface);
    /* IDirectDrawSurface::Unlock, vtable slot 0x80. */
    int32_t (*unlock)(void *surface, void *pixels);
    uint32_t (*binkSurfaceType)(void *userData, void *surface); /* IAT 0x0056F254 */
    int32_t (*binkCopyToBuffer)(void *userData, void *movie, void *destination,
        int32_t pitch, uint32_t height, uint32_t x, uint32_t y,
        uint32_t flags); /* IAT 0x0056F258 */
    void (*reportError)(void *userData, const char *message,
        const char *detail, int32_t code); /* 0x004CE6E0 */
} VideoBlitOperations;

typedef struct VideoBlitContext {
    void *const *surface;                          /* 0x00E39178 */
    const GraphicsWindowRect *screenBounds; /* 0x00E39130 */
    VideoSurfaceDesc *surfaceDesc;         /* 0x00605B78 */
    uint32_t *writeToPrimary;                    /* 0x00E92E04 */
    const char *lockError;                        /* 0x00576364 */
    const VideoBlitOperations *operations;
} VideoBlitContext;

/* Native entry 0x00413470: lock the primary surface, copy the current Bink
   frame at the screen origin plus the movie offset and unlock it. Returns 0
   only without a playing movie. */
uint8_t VideoPlayerBlit(const VideoBlitContext *context,
                                  const VideoPlayer *player);
