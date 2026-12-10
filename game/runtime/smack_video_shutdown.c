#include "pharaoh/runtime/smack_video_shutdown.h"

void pharaoh_smack_video_shutdown(
    const PharaohSmackVideoShutdownContext *context)
{
    if (context->playback_active == 0) {
        return;
    }

    if (context->resource_path_prepared == 0) {
        context->operations->change_to_media_root(
            context->operations->user_data, context->movie_path);
    }

    if (*context->movie_handle != 0) {
        context->operations->close_movie(
            context->operations->user_data, *context->movie_handle);
        *context->movie_handle = 0;
    }

    context->operations->reset_directory(
        context->operations->user_data);
}
