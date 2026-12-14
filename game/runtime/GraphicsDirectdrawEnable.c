#include "runtime/GraphicsStartup.h"
#include "runtime/CityWarningClear.h"
#include "runtime/GraphicsScreenResize.h"

enum {
    GraphicsCapabilityNumColors = 0x18,
    GraphicsCapabilityPlanes = 0x0e,
    GraphicsCapabilityBitsPerPixel = 0x0c,
    GraphicsMetricScreenWidth = 0,
    GraphicsMetricScreenHeight = 1,
    GraphicsPaletteEntryCount = 256,
    GraphicsWindowStyleIndex = -16,
    GraphicsWindowExtendedStyleIndex = -20,
    GraphicsWindowedCooperativeFlags = 0x08,
    GraphicsFullscreenCooperativeFlags = 0x13,
    GraphicsWindowedStyleKeepMask = 0x7f30ffff,
    GraphicsWindowedStyleBits = 0x00cf0000,
    GraphicsFullscreenStyleKeepMask = 0xff3bffff,
    GraphicsFullscreenStyleBits = 0x90000000,
    GraphicsFullscreenBitsPerPixel = 16,
    GraphicsDisplayMode640x480 = 1,
    GraphicsDisplayMode800x600 = 2,
    Graphics256ColorMessageId = 0x39,
    WindowZOrderTop = 0,
    WindowZOrderNotTopmost = -2,
    WindowPositionNoSize = 0x01,
    WindowPositionNoMove = 0x02,
    WindowPositionNoZOrder = 0x04,
    WindowPositionNoActivate = 0x10,
    WindowedSizeFlags =
        WindowPositionNoActivate |
        WindowPositionNoMove |
        WindowPositionNoZOrder,
    WindowedZOrderFlags =
        WindowPositionNoActivate |
        WindowPositionNoMove |
        WindowPositionNoSize,
    WindowedCenterFlags =
        WindowPositionNoActivate |
        WindowPositionNoSize |
        WindowPositionNoZOrder
};

static const char directDrawCreateFailed[] =
    "ERR:DD Enable error level:";
static const char cooperativeLevelFailed[] =
    "ERR:DD Not setCooperative Level :";
static const char cooperativeLevelSet[] = "OK :DD SetCooperative Level.";
static const char switchingToFullscreen[] =
    "OK :DD 256 cols switching to full screen.";
static const char displayModeFailed[] = "ERR:DD SetMode failed err :";
static const char windowedResolutionKept[] = "OK :DD Kept resolution.";
static const char fullscreenResolutionSet[] = "OK :DD Set resolution.";

static void SetWindowStyle(
    const GraphicsStartupOperations *operations, void *window,
    uint32_t keepMask, uint32_t styleBits)
{
    const uint32_t style = (uint32_t)operations->getWindowLong(
        operations->userData, window, GraphicsWindowStyleIndex);
    operations->setWindowLong(operations->userData, window,
        GraphicsWindowStyleIndex,
        (style & keepMask) | styleBits);
}

static int32_t SetFullscreenDisplayMode(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    void *directDrawDevice)
{
    int32_t result = operations->setDisplayMode(operations->userData,
        directDrawDevice, state->hitWidth, state->hitHeight,
        GraphicsFullscreenBitsPerPixel);

    if (result != 0) {
        GraphicsDisplayConfigure(state, operations,
            GraphicsDisplayMode800x600);
        GraphicsScreenResize(operations->screenResize);
        CityWarningClearAll(operations->cityWarningClear);
        result = operations->setDisplayMode(operations->userData,
            directDrawDevice, state->hitWidth, state->hitHeight,
            GraphicsFullscreenBitsPerPixel);
        if (result != 0) {
            GraphicsDisplayConfigure(state, operations,
                GraphicsDisplayMode640x480);
            GraphicsScreenResize(operations->screenResize);
            CityWarningClearAll(operations->cityWarningClear);
            result = operations->setDisplayMode(operations->userData,
                directDrawDevice, state->hitWidth, state->hitHeight,
                GraphicsFullscreenBitsPerPixel);
        }
    }

    return result;
}

static void ConfigureWindowedMode(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations)
{
    GraphicsWindowRect windowRect;
    GraphicsWindowRect workArea = { 0, 0, 0, 0 };
    void *const window = state->mainWindow;
    void *menu;
    uint32_t extendedStyle;
    uint32_t style;
    int32_t hasMenu;
    int32_t width;
    int32_t height;

    SetWindowStyle(operations, window, GraphicsWindowedStyleKeepMask,
        GraphicsWindowedStyleBits);

    windowRect.left = 0;
    windowRect.top = 0;
    /* The native sizes the window and the display mode by the hit-window
       cells 0x00E38D9C/0x00E38D98 (0x00426DB1, 0x00426CE1). */
    windowRect.right = (int32_t)state->hitWidth;
    windowRect.bottom = (int32_t)state->hitHeight;
    extendedStyle = (uint32_t)operations->getWindowLong(
        operations->userData, window,
        GraphicsWindowExtendedStyleIndex);
    menu = operations->getWindowMenu(operations->userData, window);
    style = (uint32_t)operations->getWindowLong(operations->userData,
        window, GraphicsWindowStyleIndex);
    hasMenu = (int32_t)(menu != NULL);
    (void)operations->adjustWindowRect(operations->userData, &windowRect,
        style, hasMenu, extendedStyle);

    state->windowOffsetX = (state->desktopWidth -
        (int32_t)state->renderWidth) / 2;
    state->windowOffsetY = (state->desktopHeight -
        (int32_t)state->renderHeight) / 2;
    width = (int32_t)((uint32_t)windowRect.right -
        (uint32_t)windowRect.left);
    height = (int32_t)((uint32_t)windowRect.bottom -
        (uint32_t)windowRect.top);

    (void)operations->setWindowPosition(operations->userData, window,
        WindowZOrderTop, 0, 0, width, height,
        WindowedSizeFlags);
    (void)operations->setWindowPosition(operations->userData, window,
        WindowZOrderNotTopmost, 0, 0, 0, 0,
        WindowedZOrderFlags);
    (void)operations->getWorkArea(operations->userData, &workArea);
    (void)operations->getWindowRect(operations->userData, window,
        &windowRect);

    /* Native code clamps this local rectangle, then positions from the saved
       center coordinates instead of using the clamped left/top values. */
    if (windowRect.left < workArea.left) {
        windowRect.left = workArea.left;
    }
    if (windowRect.top < workArea.top) {
        windowRect.top = workArea.top;
    }
    (void)operations->setWindowPosition(operations->userData, window,
        WindowZOrderTop, state->windowOffsetX,
        state->windowOffsetY, 0, 0, WindowedCenterFlags);
}

int32_t GraphicsEnableDirectDraw(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations)
{
    void *deviceContext = operations->getDeviceContext(
        operations->userData, NULL);
    void *directDrawDevice;
    int32_t planes;
    int32_t bitsPerPlane;
    int32_t result;
    int32_t createdDevice;

    (void)operations->getDeviceCapability(operations->userData,
        deviceContext, GraphicsCapabilityNumColors);
    planes = operations->getDeviceCapability(operations->userData,
        deviceContext, GraphicsCapabilityPlanes);
    bitsPerPlane = operations->getDeviceCapability(operations->userData,
        deviceContext, GraphicsCapabilityBitsPerPixel);
    state->desktopColorDepth = (uint32_t)planes * (uint32_t)bitsPerPlane;
    operations->releaseDeviceContext(operations->userData, NULL,
        deviceContext);

    state->desktopWidth = operations->getSystemMetric(
        operations->userData, GraphicsMetricScreenWidth);
    state->desktopHeight = operations->getSystemMetric(
        operations->userData, GraphicsMetricScreenHeight);

    if (state->desktopWidth < state->renderWidth &&
        state->keepWindowedMode == 0) {
        if (state->colorModeSelection == 0) {
            operations->dispatchMessage(operations->userData,
                Graphics256ColorMessageId, 0, 0);
        }
        state->colorModeSelection = 1;
    } else if (state->colorModeSelection == 0 &&
        state->keepWindowedMode == 0 &&
        state->desktopColorDepth != 16) {
        operations->dispatchMessage(operations->userData,
            Graphics256ColorMessageId, 0, 0);
        operations->reportStatus(operations->userData,
            switchingToFullscreen, 0, 0);
        state->colorModeSelection = 1;
    }

    if (state->colorModeSelection != 0) {
        (void)operations->getPaletteEntries(operations->userData, NULL,
            0, GraphicsPaletteEntryCount, state->palette);
    }

    createdDevice = (int32_t)(state->directDrawDevice == NULL);
    if (createdDevice != 0) {
        result = operations->createDirectDraw(operations->userData, NULL,
            &directDrawDevice, NULL);
        if (result != 0) {
            operations->reportStatus(operations->userData,
                directDrawCreateFailed, 0, result);
            return 0;
        }
    } else {
        directDrawDevice = state->directDrawDevice;
    }

    if (createdDevice != 0) {
        const uint32_t cooperativeFlags = state->colorModeSelection == 0
            ? GraphicsWindowedCooperativeFlags
            : GraphicsFullscreenCooperativeFlags;
        result = operations->setCooperativeLevel(operations->userData,
            directDrawDevice, state->mainWindow, cooperativeFlags);
        if (result != 0) {
            operations->reportStatus(operations->userData,
                cooperativeLevelFailed, 0, result);
            return 0;
        }
        operations->reportStatus(operations->userData,
            cooperativeLevelSet, 0, 0);
    }

    if (state->colorModeSelection == 0) {
        ConfigureWindowedMode(state, operations);
        operations->reportStatus(operations->userData,
            windowedResolutionKept, 0, 0);
    } else {
        SetWindowStyle(operations, state->mainWindow,
            (uint32_t)GraphicsFullscreenStyleKeepMask,
            (uint32_t)GraphicsFullscreenStyleBits);
        result = SetFullscreenDisplayMode(state, operations,
            directDrawDevice);
        if (result != 0) {
            operations->reportStatus(operations->userData,
                displayModeFailed, 0, result);
            return 0;
        }
        operations->reportStatus(operations->userData,
            fullscreenResolutionSet, 0, 0);
    }

    state->directDrawDevice = directDrawDevice;
    return 1;
}
