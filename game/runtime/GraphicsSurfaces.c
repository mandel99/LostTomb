#include "runtime/GraphicsStartup.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum {
    PrimarySurfaceDescriptionSize = 0x6c,
    PrimarySurfaceDescriptionFlags = 0x01,
    PrimarySurfaceCapability = 0x0200,
    OffscreenSurfaceDescriptionFlags = 0x07,
    OffscreenSurfaceCapability = 0x0040,
    SystemMemorySurfaceCapability = 0x0800,
    SurfaceLockWait = 0x01,
    PixelMaskRgb655Red = 0xfc00,
    PixelMaskRgb565Green = 0x07e0,
    PixelMaskRgb556Blue = 0x003f,
    PixelFormatRgb655 = 0x0655,
    PixelFormatRgb565 = 0x0565,
    PixelFormatRgb556 = 0x0556,
    PixelFormatRgb555 = 0x0555,
    PixelFormatSelection655 = 3,
    PixelFormatSelection565 = 2,
    PixelFormatSelection556 = 1,
    PixelFormatSelection555 = 0
};

static const char statusCreateOneVramAndSystem[] =
    "OK :DD Creating one Vram and one system surface.";
static const char statusCreateOneVram[] = "OK :DD Creating one Vram only.";
static const char errorCreateSurfaceWindowed[] =
    "ERR:DD CreateSurface failed3:";
static const char errorCreateSurfaceFullscreen[] =
    "ERR:DD CreateSurface failed2:";
static const char statusPrimaryLockOk[] =
    "OK :DD can lock primary surface ";
static const char errorPrimaryLock[] = "ERR:DD surface lock error:";
static const char errorCreateBackbuffer[] =
    "ERR:DD Cant create(W) backbuffer1.";
static const char errorCreateClipper[] = "ERR:DD Cant create clipper.";
static const char errorSetClipperWindow[] =
    "ERR:DD Cant set clipper window handle.";
static const char errorAttachClipper[] =
    "ERR:DD Cant attach clipper to front buffer.";
static const char statusSurfacesClipperReady[] =
    "OK :DD Surfaces created and clipper attached.";
static const char statusSurfaceReady[] = "OK :DD Surface created.";
static const char statusRgb655[] = "OK :DD surface_format is RGB 655.";
static const char statusRgb565[] = "OK :DD surface_format is RGB 565.";
static const char statusRgb556[] = "OK :DD surface_format is RGB 556.";
static const char statusRgb555[] = "OK :DD surface_format is RGB 555.";
static const char errorUnsupportedRgb[] =
    "ERR:DD unsupported RGB format, trying RGB565 format";
static const char formatChanged[] =
    "ERR: 16-bit surface format changed from %d to %d";
static const char errorExtraSurface[] = "ERR:DD ExtraSurface failed.";

typedef struct DirectDrawErrorCharacter {
    uint32_t result;
    uint8_t character;
} DirectDrawErrorCharacter;

static const DirectDrawErrorCharacter directDrawErrorCharacters[] = {
    { UINT32_C(0x88760005), UINT8_C(1) },
    { UINT32_C(0x8876000a), UINT8_C(2) },
    { UINT32_C(0x88760014), UINT8_C(3) },
    { UINT32_C(0x88760028), UINT8_C(4) },
    { UINT32_C(0x88760037), UINT8_C(5) },
    { UINT32_C(0x80004005), UINT8_C(6) },
    { UINT32_C(0x8876005a), UINT8_C(7) },
    { UINT32_C(0x8876005f), UINT8_C(8) },
    { UINT32_C(0x88760064), UINT8_C(9) },
    { UINT32_C(0x8876006e), UINT8_C(10) },
    { UINT32_C(0x88760078), UINT8_C(11) },
    { UINT32_C(0x88760082), UINT8_C(12) },
    { UINT32_C(0x80070057), UINT8_C(13) },
    { UINT32_C(0x88760091), UINT8_C(14) },
    { UINT32_C(0x88760096), UINT8_C(15) },
    { UINT32_C(0x887600a0), UINT8_C(16) },
    { UINT32_C(0x887600aa), UINT8_C(17) },
    { UINT32_C(0x887600b4), UINT8_C(18) },
    { UINT32_C(0x887600cd), UINT8_C(19) },
    { UINT32_C(0x887600d2), UINT8_C(20) },
    { UINT32_C(0x887600d4), UINT8_C(21) },
    { UINT32_C(0x887600d7), UINT8_C(22) },
    { UINT32_C(0x887600dc), UINT8_C(23) },
    { UINT32_C(0x887600de), UINT8_C(24) },
    { UINT32_C(0x887600e1), UINT8_C(25) },
    { UINT32_C(0x887600e6), UINT8_C(26) },
    { UINT32_C(0x887600f0), UINT8_C(27) },
    { UINT32_C(0x887600fa), UINT8_C(28) },
    { UINT32_C(0x887600ff), UINT8_C(29) },
    { UINT32_C(0x88760104), UINT8_C(30) },
    { UINT32_C(0x88760118), UINT8_C(31) },
    { UINT32_C(0x88760122), UINT8_C(32) },
    { UINT32_C(0x88760136), UINT8_C(33) },
    { UINT32_C(0x8876013c), UINT8_C(34) },
    { UINT32_C(0x8876013d), UINT8_C(35) },
    { UINT32_C(0x88760140), UINT8_C(36) },
    { UINT32_C(0x8876014a), UINT8_C(37) },
    { UINT32_C(0x8876014f), UINT8_C(38) },
    { UINT32_C(0x88760154), UINT8_C(39) },
    { UINT32_C(0x8876015e), UINT8_C(40) },
    { UINT32_C(0x88760168), UINT8_C(41) },
    { UINT32_C(0x8007000e), UINT8_C(42) },
    { UINT32_C(0x8876017c), UINT8_C(43) },
    { UINT32_C(0x8876017e), UINT8_C(44) },
    { UINT32_C(0x88760180), UINT8_C(45) },
    { UINT32_C(0x88760183), UINT8_C(46) },
    { UINT32_C(0x88760190), UINT8_C(47) },
    { UINT32_C(0x8876019a), UINT8_C(48) },
    { UINT32_C(0x887601a4), UINT8_C(49) },
    { UINT32_C(0x887601ae), UINT8_C(50) },
    { UINT32_C(0x887601b3), UINT8_C(51) },
    { UINT32_C(0x887601b8), UINT8_C(52) },
    { UINT32_C(0x887601c2), UINT8_C(53) },
    { UINT32_C(0x887601cc), UINT8_C(54) },
    { UINT32_C(0x887601d6), UINT8_C(55) },
    { UINT32_C(0x887601e0), UINT8_C(56) },
    { UINT32_C(0x887601ea), UINT8_C(57) },
    { UINT32_C(0x80004001), UINT8_C(58) },
    { UINT32_C(0x887601fe), UINT8_C(59) },
    { UINT32_C(0x88760208), UINT8_C(60) },
    { UINT32_C(0x88760219), UINT8_C(61) },
    { UINT32_C(0x8876021c), UINT8_C(62) },
    { UINT32_C(0x88760230), UINT8_C(63) },
    { UINT32_C(0x88760231), UINT8_C(64) },
    { UINT32_C(0x88760232), UINT8_C(65) },
    { UINT32_C(0x88760233), UINT8_C(66) },
    { UINT32_C(0x88760234), UINT8_C(67) },
    { UINT32_C(0x88760235), UINT8_C(68) },
    { UINT32_C(0x88760236), UINT8_C(69) },
    { UINT32_C(0x88760237), UINT8_C(70) },
    { UINT32_C(0x88760238), UINT8_C(71) },
    { UINT32_C(0x88760239), UINT8_C(72) },
    { UINT32_C(0x8876023a), UINT8_C(73) },
    { UINT32_C(0x8876023b), UINT8_C(74) },
    { UINT32_C(0x8876023c), UINT8_C(75) },
    { UINT32_C(0x8876023d), UINT8_C(76) },
    { UINT32_C(0x8876023e), UINT8_C(77) },
    { UINT32_C(0x8876023f), UINT8_C(78) },
    { UINT32_C(0x88760240), UINT8_C(79) },
    { UINT32_C(0x88760241), UINT8_C(80) },
    { UINT32_C(0x88760242), UINT8_C(81) },
    { UINT32_C(0x88760243), UINT8_C(82) },
    { UINT32_C(0x88760244), UINT8_C(83) },
    { UINT32_C(0x88760245), UINT8_C(84) },
    { UINT32_C(0x88760246), UINT8_C(85) },
    { UINT32_C(0x88760247), UINT8_C(86) },
    { UINT32_C(0x88760248), UINT8_C(87) },
    { UINT32_C(0x88760249), UINT8_C(88) },
    { UINT32_C(0x8876024a), UINT8_C(89) },
    { UINT32_C(0x8876024b), UINT8_C(90) },
    { UINT32_C(0x8876024c), UINT8_C(91) },
    { UINT32_C(0x8876024d), UINT8_C(92) },
    { UINT32_C(0x8876024e), UINT8_C(93) },
    { UINT32_C(0x8876024f), UINT8_C(94) },
    { UINT32_C(0x88760250), UINT8_C(95) },
    { UINT32_C(0x8876026c), UINT8_C(96) },
    { UINT32_C(0x88760280), UINT8_C(97) },
    { UINT32_C(0x88760294), UINT8_C(98) },
};

char GraphicsHresultErrorCharacter(int32_t result)
{
    const uint32_t resultBits = (uint32_t)result;
    for (size_t index = 0;
         index < sizeof directDrawErrorCharacters /
             sizeof directDrawErrorCharacters[0];
         ++index) {
        if (directDrawErrorCharacters[index].result == resultBits) {
            return (char)directDrawErrorCharacters[index].character;
        }
    }
    return result == -INT32_C(0x7789fd58) ? 'c' : 'd';
}

void *GraphicsOffscreenSurfaceCreate(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    uint32_t width, uint32_t height, int32_t systemMemory)
{
    const DirectDrawSurfaceDescription description = {
        PrimarySurfaceDescriptionSize,
        OffscreenSurfaceDescriptionFlags,
        width,
        height,
        OffscreenSurfaceCapability |
            (systemMemory != 0 ? SystemMemorySurfaceCapability : 0)
    };
    void *surface = NULL;
    const int32_t result = operations->createSurface(operations->userData,
        state->directDrawDevice, &description, &surface);

    if (result != 0) {
        operations->reportStatus(operations->userData,
            errorExtraSurface, 0, 0);
        return NULL;
    }
    return surface;
}

int32_t GraphicsSurfacesCreate(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations)
{
    const int32_t previousPixelFormat =
        state->surfacePixelFormatSelection;
    const int32_t windowed = state->colorModeSelection == 0;
    const DirectDrawSurfaceDescription primaryDescription = {
        PrimarySurfaceDescriptionSize,
        PrimarySurfaceDescriptionFlags,
        0,
        0,
        PrimarySurfaceCapability
    };
    DirectDrawSurfaceLockResult primaryLock = { 0 };
    DirectDrawSurfaceLockResult backBufferLock = { 0 };
    DirectDrawPixelMasks masks = { 0, 0, 0 };
    int32_t result;

    operations->reportStatus(operations->userData,
        windowed ? statusCreateOneVramAndSystem : statusCreateOneVram,
        0, 0);
    result = operations->createSurface(operations->userData,
        state->directDrawDevice, &primaryDescription,
        &state->primarySurface);
    if (result != 0) {
        operations->reportStatus(operations->userData,
            windowed ? errorCreateSurfaceWindowed :
                errorCreateSurfaceFullscreen,
            0, result);
        return 0;
    }

    state->primarySurfaceLockStatus = 0;
    result = operations->lockSurface(operations->userData,
        state->primarySurface, SurfaceLockWait, &primaryLock);
    if (result == 0) {
        operations->reportStatus(operations->userData,
            statusPrimaryLockOk, 0, 0);
        state->primarySurfaceLockStatus = 0;
        operations->unlockSurface(operations->userData,
            state->primarySurface);
    } else {
        operations->reportStatus(operations->userData, errorPrimaryLock,
            0, (int32_t)GraphicsHresultErrorCharacter(result) + 1);
    }

    /* The native passes the hit-window size 0x00E38D9C/0x00E38D98
       (0x004270E6), not the render size. */
    state->backBufferSurface = GraphicsOffscreenSurfaceCreate(
        state, operations, (uint32_t)state->hitWidth,
        (uint32_t)state->hitHeight, 1);
    if (state->backBufferSurface == NULL) {
        operations->reportStatus(operations->userData,
            errorCreateBackbuffer, 0, 0);
        return 0;
    }

    result = operations->lockSurface(operations->userData,
        state->backBufferSurface, SurfaceLockWait, &backBufferLock);
    if (result == 0) {
        state->backBufferPixels = backBufferLock.pixels;
        operations->unlockSurface(operations->userData,
            state->backBufferSurface);
    }

    if (windowed != 0) {
        result = operations->createClipper(operations->userData,
            state->directDrawDevice, &state->graphicsClipper);
        if (result != 0) {
            operations->reportStatus(operations->userData,
                errorCreateClipper, 0, 0);
            return 0;
        }
        result = operations->setClipperWindow(operations->userData,
            state->graphicsClipper, state->mainWindow);
        if (result != 0) {
            operations->reportStatus(operations->userData,
                errorSetClipperWindow, 0, 0);
            return 0;
        }
        result = operations->attachSurfaceClipper(operations->userData,
            state->primarySurface, state->graphicsClipper);
        if (result != 0) {
            operations->reportStatus(operations->userData,
                errorAttachClipper, 0, 0);
            return 0;
        }
        operations->reportStatus(operations->userData,
            statusSurfacesClipperReady, 0, 0);
    } else {
        operations->reportStatus(operations->userData,
            statusSurfaceReady, 0, 0);
    }

    (void)operations->getSurfacePixelMasks(operations->userData,
        state->primarySurface, &masks);
    if (masks.red == PixelMaskRgb655Red) {
        state->colorModeCode = PixelFormatRgb655;
        state->surfacePixelFormatSelection =
            PixelFormatSelection655;
        operations->reportStatus(operations->userData, statusRgb655,
            0, 0);
    } else if (masks.green == PixelMaskRgb565Green) {
        state->colorModeCode = PixelFormatRgb565;
        state->surfacePixelFormatSelection =
            PixelFormatSelection565;
        operations->reportStatus(operations->userData, statusRgb565,
            0, 0);
    } else if (masks.blue == PixelMaskRgb556Blue) {
        state->colorModeCode = PixelFormatRgb556;
        state->surfacePixelFormatSelection =
            PixelFormatSelection556;
        operations->reportStatus(operations->userData, statusRgb556,
            0, 0);
    } else {
        state->colorModeCode = PixelFormatRgb555;
        state->surfacePixelFormatSelection =
            PixelFormatSelection555;
        operations->reportStatus(operations->userData, statusRgb555,
            0, 0);
    }

    if (state->surfacePixelFormatSelection ==
            PixelFormatSelection556 ||
        state->surfacePixelFormatSelection ==
            PixelFormatSelection655) {
        operations->reportStatus(operations->userData,
            errorUnsupportedRgb, 0, 0);
        state->colorModeCode = PixelFormatRgb565;
        state->surfacePixelFormatSelection =
            PixelFormatSelection565;
    }

    if (operations->getCurrentWindowId(operations->userData) != 0 &&
        state->surfacePixelFormatSelection != previousPixelFormat) {
        char message[100];
        (void)snprintf(message, sizeof message, formatChanged,
            previousPixelFormat, state->surfacePixelFormatSelection);
        operations->reportStatus(operations->userData, message, 0, 0);
        state->surfacePixelFormatSelection = previousPixelFormat;
    }
    return 1;
}

