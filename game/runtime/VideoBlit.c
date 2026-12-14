#include "runtime/VideoBlit.h"

#include <stddef.h>
#include <string.h>

enum {
    VideoBlitSurfaceLost = (int32_t)0x887601C2u,
    VideoBlitLockWait = 1
};

uint8_t VideoPlayerBlit(const VideoBlitContext *context,
                                  const VideoPlayer *player)
{
    const VideoBlitOperations *const operations = context->operations;
    VideoSurfaceDesc *const desc = context->surfaceDesc;
    int32_t result;

    if (player->movie == NULL || player->stopped != 0) {
        return 0;
    }

    memset(desc, 0, sizeof(*desc));
    desc->size = sizeof(*desc);
    result = operations->lock(*context->surface, NULL, desc,
        VideoBlitLockWait, NULL);
    while (result == VideoBlitSurfaceLost) {
        if (operations->restore(*context->surface) != 0) {
            return 1;
        }
        result = operations->lock(*context->surface, NULL, desc,
            VideoBlitLockWait, NULL);
    }
    if (result != 0) {
        operations->reportError(operations->userData, context->lockError,
            NULL, (int32_t)GraphicsHresultErrorCharacter(result) + 1);
        *context->writeToPrimary = 0;
        return 1;
    }

    {
        const int32_t x = player->x + context->screenBounds->left;
        const int32_t y = player->y + context->screenBounds->top;
        const BinkMovieHeader *const movie =
            (const BinkMovieHeader *)player->movie;
        const uint32_t type = operations->binkSurfaceType(operations->userData,
            *context->surface);
        /* The native display is 16-bit (x * 2); a host surface with another
           pixel size takes the column offset from its own format. */
        const int32_t pixelBytes = desc->rgbBitCount >= 8u ?
            (int32_t)(desc->rgbBitCount / 8u) : 2;
        (void)operations->binkCopyToBuffer(operations->userData, player->movie,
            (uint8_t *)desc->surface + desc->pitch * y + x * pixelBytes, desc->pitch,
            movie->height, 0, 0, type);
        (void)operations->unlock(*context->surface, desc->surface);
    }
    return 1;
}
