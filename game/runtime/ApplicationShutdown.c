#include "runtime/ApplicationShutdown.h"

void ApplicationShutdownFinish(
    const ApplicationShutdownContext *context)
{
    VideoPlayer *const player = *context->videoPlayer;

    if (player != NULL) {
        VideoPlayerClose(player, context->videoBackend);
        context->operations->releaseVideoPlayerStorage(
            context->operations->userData, player);
        *context->videoPlayer = NULL;
    }

    context->operations->coUninitialize(context->operations->userData);
    context->operations->reportNormalExit(context->operations->userData);
}
