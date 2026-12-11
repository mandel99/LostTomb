#ifndef PHARAOH_RUNTIME_VIDEO_BLIT_H
#define PHARAOH_RUNTIME_VIDEO_BLIT_H

#include <stddef.h>
#include <stdint.h>
#include "pharaoh/runtime/graphics_startup.h"
#include "pharaoh/runtime/video_player.h"

/* The 0x6C-byte DirectDraw surface description the blit locks with. */
typedef struct PharaohVideoSurfaceDesc {
    uint32_t size;
    uint32_t flags;
    uint32_t height;
    uint32_t width;
    int32_t pitch;              /* +0x10 */
    uint32_t reserved_14[4];
    void *surface;              /* +0x24 */
    uint32_t reserved_28[11];
    uint32_t rgb_bit_count;     /* +0x54, ddpfPixelFormat.dwRGBBitCount */
    uint32_t reserved_58[5];
} PharaohVideoSurfaceDesc;

_Static_assert(offsetof(PharaohVideoSurfaceDesc, rgb_bit_count) == 0x54,
    "DirectDraw pixel format bit count");
_Static_assert(sizeof(PharaohVideoSurfaceDesc) == 0x6c,
    "DirectDraw surface description size");

typedef struct PharaohVideoBlitOperations {
    void *user_data;
    /* IDirectDrawSurface::Lock, vtable slot 0x64. */
    int32_t (*lock)(void *surface, const void *rect,
        PharaohVideoSurfaceDesc *desc, uint32_t flags, void *event);
    /* IDirectDrawSurface::Restore, vtable slot 0x6C. */
    int32_t (*restore)(void *surface);
    /* IDirectDrawSurface::Unlock, vtable slot 0x80. */
    int32_t (*unlock)(void *surface, void *pixels);
    uint32_t (*bink_surface_type)(void *user_data, void *surface); /* IAT 0x0056F254 */
    int32_t (*bink_copy_to_buffer)(void *user_data, void *movie, void *destination,
        int32_t pitch, uint32_t height, uint32_t x, uint32_t y,
        uint32_t flags); /* IAT 0x0056F258 */
    void (*report_error)(void *user_data, const char *message,
        const char *detail, int32_t code); /* 0x004CE6E0 */
} PharaohVideoBlitOperations;

typedef struct PharaohVideoBlitContext {
    void *const *surface;                          /* 0x00E39178 */
    const PharaohGraphicsWindowRect *screen_bounds; /* 0x00E39130 */
    PharaohVideoSurfaceDesc *surface_desc;         /* 0x00605B78 */
    uint32_t *write_to_primary;                    /* 0x00E92E04 */
    const char *lock_error;                        /* 0x00576364 */
    const PharaohVideoBlitOperations *operations;
} PharaohVideoBlitContext;

/* Native entry 0x00413470: lock the primary surface, copy the current Bink
   frame at the screen origin plus the movie offset and unlock it. Returns 0
   only without a playing movie. */
uint8_t pharaoh_video_player_blit(const PharaohVideoBlitContext *context,
                                  const PharaohVideoPlayer *player);

#endif
