#include "pharaoh/runtime/graphics_frame_restore.h"
#include "pharaoh/core/memory_strings.h"

static const char front_restore_error[] =
    "ERR:Can't restore front buffer.  ";
static const char back_restore_error[] =
    "ERR:Can't restore back buffer.  ";

int32_t pharaoh_graphics_frame_restore_surfaces(
    const PharaohGraphicsFrameRestoreContext *context)
{
    const PharaohGraphicsFrameRestoreOperations *const operations =
        context->operations;

    if (context->front_surface != NULL &&
        operations->restore_surface(operations->user_data,
            context->front_surface) == 0) {
        if (context->back_surface != NULL &&
            operations->restore_surface(operations->user_data,
                context->back_surface) == 0) {
            return 1;
        }
        pharaoh_status_log_format(back_restore_error, NULL, 0,
            context->status_state, context->status_operations);
        return 0;
    }

    pharaoh_status_log_format(front_restore_error, NULL, 0,
        context->status_state, context->status_operations);
    return 0;
}

void pharaoh_graphics_frame_present(
    const PharaohGraphicsFramePresentContext *context)
{
    PharaohGraphicsWindowRect destination;
    PharaohGraphicsWindowRect source = {
        0, 0, context->screen_width, context->screen_height
    };
    const PharaohGraphicsFramePresentOperations *const operations =
        context->operations;

    pharaoh_memory_copy_forward(
        (const unsigned char *)context->screen_bounds,
        (unsigned char *)&destination, (int)sizeof(destination));
    if (context->front_surface == NULL || context->back_surface == NULL)
        return;
    if (context->use_fast_blit == 0) {
        (void)operations->blit(operations->user_data,
            context->front_surface, &destination, context->back_surface,
            &source, 0, NULL);
    } else {
        (void)operations->blit_fast(operations->user_data,
            context->front_surface, 0, 0, context->back_surface,
            context->screen_bounds, 0);
    }
}
