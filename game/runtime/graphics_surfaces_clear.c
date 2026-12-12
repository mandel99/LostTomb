#include "pharaoh/runtime/graphics_startup.h"

enum {
    GRAPHICS_CLEAR_SURFACE_FLAGS = 0x01000400,
    GRAPHICS_CLEAR_BACK_SURFACE_FAILED = 1,
    GRAPHICS_CLEAR_FRONT_SURFACE_FAILED = 2
};

static const char graphics_clear_failed[] =
    "ERR:DD Clearing Fill failed no:";

/* The native fills the front surface only after the back-surface fill
   succeeded (0x00426F9C); a failed fill reports which surface failed. */
int32_t pharaoh_graphics_surfaces_clear(
    PharaohGraphicsStartupState *state,
    const PharaohGraphicsStartupOperations *operations)
{
    int32_t failed_surface;

    operations->update_window(operations->user_data, state->main_window);
    if (operations->fill_surface(operations->user_data,
            state->back_buffer_surface, GRAPHICS_CLEAR_SURFACE_FLAGS, 0) != 0) {
        failed_surface = GRAPHICS_CLEAR_BACK_SURFACE_FAILED;
    } else if (operations->fill_surface(operations->user_data,
            state->primary_surface, GRAPHICS_CLEAR_SURFACE_FLAGS, 0) != 0) {
        failed_surface = GRAPHICS_CLEAR_FRONT_SURFACE_FAILED;
    } else {
        return 1;
    }

    operations->report_status(operations->user_data,
        graphics_clear_failed, 0, failed_surface);
    return 0;
}
