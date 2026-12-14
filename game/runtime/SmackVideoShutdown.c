#include "runtime/SmackVideoShutdown.h"

void SmackVideoShutdown(
    const SmackVideoShutdownContext *context)
{
    if (context->playbackActive == 0) {
        return;
    }

    if (context->resourcePathPrepared == 0) {
        context->operations->changeToMediaRoot(
            context->operations->userData, context->moviePath);
    }

    if (*context->movieHandle != 0) {
        context->operations->closeMovie(
            context->operations->userData, *context->movieHandle);
        *context->movieHandle = 0;
    }

    context->operations->resetDirectory(
        context->operations->userData);
}
