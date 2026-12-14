#include "runtime/GraphicsFrameRestore.h"
#include "core/MemoryStrings.h"

static const char frontRestoreError[] =
    "ERR:Can't restore front buffer.  ";
static const char backRestoreError[] =
    "ERR:Can't restore back buffer.  ";

int32_t GraphicsFrameRestoreSurfaces(
    const GraphicsFrameRestoreContext *context)
{
    const GraphicsFrameRestoreOperations *const operations =
        context->operations;

    if (context->frontSurface != NULL &&
        operations->restoreSurface(operations->userData,
            context->frontSurface) == 0) {
        if (context->backSurface != NULL &&
            operations->restoreSurface(operations->userData,
                context->backSurface) == 0) {
            return 1;
        }
        StatusLogFormat(backRestoreError, NULL, 0,
            context->statusState, context->statusOperations);
        return 0;
    }

    StatusLogFormat(frontRestoreError, NULL, 0,
        context->statusState, context->statusOperations);
    return 0;
}

void GraphicsFramePresent(
    const GraphicsFramePresentContext *context)
{
    GraphicsWindowRect destination;
    GraphicsWindowRect source = {
        0, 0, context->screenWidth, context->screenHeight
    };
    const GraphicsFramePresentOperations *const operations =
        context->operations;

    MemoryCopyForward(
        (const unsigned char *)context->screenBounds,
        (unsigned char *)&destination, (int)sizeof(destination));
    if (context->frontSurface == NULL || context->backSurface == NULL)
        return;
    if (context->useFastBlit == 0) {
        (void)operations->blit(operations->userData,
            context->frontSurface, &destination, context->backSurface,
            &source, 0, NULL);
    } else {
        (void)operations->blitFast(operations->userData,
            context->frontSurface, 0, 0, context->backSurface,
            context->screenBounds, 0);
    }
}
