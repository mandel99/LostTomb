#include "runtime/GraphicsScreenResize.h"

enum {
    SoftwareFramebufferMinimumBytes = 1200000,
    SoftwareFramebufferBytesPerPixel = 2
};

void GraphicsScreenResize(
    const GraphicsScreenResizeContext *context)
{
    uint8_t **const framebuffer = context->softwareFramebuffer;

    SidebarInitPositions((uint32_t)*context->renderWidth,
        context->sidebarPositions);
    SpriteReleasePixels(context->spritePixelContext,
        context->spritePixels, 1);

    if (*framebuffer != NULL) {
        context->memoryOperations->release(
            context->memoryOperations->userData, *framebuffer);
    }

    const uint32_t wrappedByteCount =
        (uint32_t)*context->renderHeight *
        (uint32_t)*context->renderWidth *
        SoftwareFramebufferBytesPerPixel;
    const uint32_t allocationBytes =
        (int32_t)wrappedByteCount >
            SoftwareFramebufferMinimumBytes
        ? wrappedByteCount
        : SoftwareFramebufferMinimumBytes;
    *framebuffer = context->memoryOperations->allocate(
        context->memoryOperations->userData, allocationBytes);

    context->cityView->screenWidth = *context->renderWidth;
    if (context->viewportWithoutSidebar == 1) {
        CityViewSetViewportWithoutSidebar(context->cityView);
    } else {
        CityViewSetViewportWithSidebar(context->cityView);
    }
    CityViewCalculateMapBounds(context->cityView);
    CityViewCheckCameraBoundaries(context->cityView);
}
