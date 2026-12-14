#include "runtime/GraphicsStartup.h"

enum {
    SurfaceLockWait = 0x01,
    Rgb565RedMask = 0xf800,
    Rgb565GreenMask = 0x07e0,
    Rgb565BlueMask = 0x001f,
    Rgb555RedMask = 0x7c00,
    Rgb555GreenMask = 0x03e0,
    Rgb555BlueMask = 0x001f
};

static const char frontSurfacePointerFormat[] = "Front Surface Ptr: %x\n";
static const char backSurfacePointerFormat[] = "Back Surface Ptr: %x\n";
static const char foregroundLockError[] = "Unable to lock fg surface\n";
static const char backgroundLockError[] = "Unable to lock bg surface\n";

int32_t GraphicsSurfaceContextInitialize(
    GraphicsSurfaceContext *context,
    void *frontSurface, void *backSurface,
    const GraphicsStartupOperations *operations)
{
    DirectDrawSurfaceLockResult frontLock = { 0 };
    DirectDrawSurfaceLockResult backLock = { 0 };
    int32_t result;

    context->frontSurface = frontSurface;
    context->backSurface = backSurface;

    result = operations->lockSurface(operations->userData,
        context->frontSurface, SurfaceLockWait, &frontLock);
    if (result == 0) {
        context->pixels[ScreenFadeFrontPixels] = frontLock.pixels;
        operations->unlockSurface(operations->userData,
            context->frontSurface);
        operations->outputSurfaceDebug(operations->userData,
            frontSurfacePointerFormat,
            context->pixels[ScreenFadeFrontPixels]);
    } else {
        operations->outputSurfaceDebug(operations->userData,
            foregroundLockError, NULL);
    }

    result = operations->lockSurface(operations->userData,
        context->backSurface, SurfaceLockWait, &backLock);
    if (result == 0) {
        context->pixels[ScreenFadeBackPixels] = backLock.pixels;
        operations->unlockSurface(operations->userData,
            context->backSurface);
        operations->outputSurfaceDebug(operations->userData,
            backSurfacePointerFormat,
            context->pixels[ScreenFadeBackPixels]);
    } else {
        operations->outputSurfaceDebug(operations->userData,
            backgroundLockError, NULL);
    }

    context->width = (int32_t)backLock.width;
    context->height = (int32_t)backLock.height;

    if (backLock.pixelMasks.red == Rgb565RedMask &&
        backLock.pixelMasks.green == Rgb565GreenMask &&
        backLock.pixelMasks.blue == Rgb565BlueMask) {
        context->pixelFormat = ScreenFadeFormatRgb565;
        return 1;
    }
    if (backLock.pixelMasks.red == Rgb555RedMask &&
        backLock.pixelMasks.green == Rgb555GreenMask &&
        backLock.pixelMasks.blue == Rgb555BlueMask) {
        context->pixelFormat = ScreenFadeFormatRgb555;
        return 1;
    }

    context->pixelFormat = ScreenFadeFormatUnsupported;
    return 0;
}
