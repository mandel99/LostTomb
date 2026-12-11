#include "pharaoh/runtime/video_blit.h"

#include <stddef.h>
#include <string.h>

enum {
    VIDEO_BLIT_SURFACE_LOST = (int32_t)0x887601C2u,
    VIDEO_BLIT_LOCK_WAIT = 1
};

uint8_t pharaoh_video_player_blit(const PharaohVideoBlitContext *context,
                                  const PharaohVideoPlayer *player)
{
    const PharaohVideoBlitOperations *const operations = context->operations;
    PharaohVideoSurfaceDesc *const desc = context->surface_desc;
    int32_t result;

    if (player->movie == NULL || player->stopped != 0) {
        return 0;
    }

    memset(desc, 0, sizeof(*desc));
    desc->size = sizeof(*desc);
    result = operations->lock(*context->surface, NULL, desc,
        VIDEO_BLIT_LOCK_WAIT, NULL);
    while (result == VIDEO_BLIT_SURFACE_LOST) {
        if (operations->restore(*context->surface) != 0) {
            return 1;
        }
        result = operations->lock(*context->surface, NULL, desc,
            VIDEO_BLIT_LOCK_WAIT, NULL);
    }
    if (result != 0) {
        operations->report_error(operations->user_data, context->lock_error,
            NULL, (int32_t)pharaoh_graphics_hresult_error_character(result) + 1);
        *context->write_to_primary = 0;
        return 1;
    }

    {
        const int32_t x = player->x + context->screen_bounds->left;
        const int32_t y = player->y + context->screen_bounds->top;
        const PharaohBinkMovieHeader *const movie =
            (const PharaohBinkMovieHeader *)player->movie;
        const uint32_t type = operations->bink_surface_type(operations->user_data,
            *context->surface);
        /* The native display is 16-bit (x * 2); a host surface with another
           pixel size takes the column offset from its own format. */
        const int32_t pixel_bytes = desc->rgb_bit_count >= 8u ?
            (int32_t)(desc->rgb_bit_count / 8u) : 2;
        (void)operations->bink_copy_to_buffer(operations->user_data, player->movie,
            (uint8_t *)desc->surface + desc->pitch * y + x * pixel_bytes, desc->pitch,
            movie->height, 0, 0, type);
        (void)operations->unlock(*context->surface, desc->surface);
    }
    return 1;
}
