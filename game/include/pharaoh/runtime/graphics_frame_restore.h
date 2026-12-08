#ifndef PHARAOH_RUNTIME_GRAPHICS_FRAME_RESTORE_H
#define PHARAOH_RUNTIME_GRAPHICS_FRAME_RESTORE_H

#include <stdint.h>
#include "pharaoh/runtime/graphics_startup.h"
#include "pharaoh/runtime/status_log_format.h"

typedef struct PharaohGraphicsFrameRestoreOperations {
    void *user_data;
    int32_t (*restore_surface)(void *user_data, void *surface);
} PharaohGraphicsFrameRestoreOperations;

typedef struct PharaohGraphicsFrameRestoreContext {
    void *front_surface;
    void *back_surface;
    PharaohStatusLogFormatState *status_state;
    const PharaohStatusLogFormatOperations *status_operations;
    const PharaohGraphicsFrameRestoreOperations *operations;
} PharaohGraphicsFrameRestoreContext;

/* Native entry 0x004CFFE0. */
int32_t pharaoh_graphics_frame_restore_surfaces(
    const PharaohGraphicsFrameRestoreContext *context);

typedef struct PharaohGraphicsFramePresentOperations {
    void *user_data;
    int32_t (*blit)(void *user_data, void *destination_surface,
        const PharaohGraphicsWindowRect *destination,
        void *source_surface, const PharaohGraphicsWindowRect *source,
        uint32_t flags, void *effects);
    int32_t (*blit_fast)(void *user_data, void *destination_surface,
        int32_t x, int32_t y, void *source_surface,
        const PharaohGraphicsWindowRect *source, uint32_t flags);
} PharaohGraphicsFramePresentOperations;

typedef struct PharaohGraphicsFramePresentContext {
    void *front_surface;
    void *back_surface;
    const PharaohGraphicsWindowRect *screen_bounds; /* 0x00E39130 */
    int32_t screen_width; /* 0x00E38DB0 */
    int32_t screen_height; /* 0x00E38DAC */
    int32_t use_fast_blit; /* 0x00E38E5C */
    const PharaohGraphicsFramePresentOperations *operations;
} PharaohGraphicsFramePresentContext;

/* Complete typed translation of native 0x004D03F0. */
void pharaoh_graphics_frame_present(
    const PharaohGraphicsFramePresentContext *context);

#endif
