#include "runtime/GraphicsStartup.h"

enum {
    DisplayMode640x480 = 1,
    DisplayMode800x600 = 2,
    DisplayMode1024x768 = 3,
    DesignWidth = 640,
    DesignHeight = 480,
    BytesPerPixel = 2,
    WindowStyleIndex = -16,
    WindowExtendedStyleIndex = -20,
    WindowZOrderTop = 0,
    WindowZOrderNotTopmost = -2,
    WindowSizeFlags = 0x16,
    WindowZOrderFlags = 0x13
};

void GraphicsDisplaySizeSelect(
    GraphicsStartupState *state, int32_t displayMode)
{
    if (displayMode == DisplayMode640x480) {
        state->renderWidth = 640;
        state->renderHeight = 480;
    } else if (displayMode == DisplayMode800x600) {
        state->renderWidth = 800;
        state->renderHeight = 600;
    } else if (displayMode == DisplayMode1024x768) {
        state->renderWidth = 1024;
        state->renderHeight = 768;
    }
}

void GraphicsDisplayConfigure(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    int32_t displayMode)
{
    GraphicsWindowRect adjusted;
    const void *menu;
    uint32_t extendedStyle;
    uint32_t style;

    GraphicsDisplaySizeSelect(state, displayMode);
    state->displayModeSelection = displayMode;
    state->screenWidth = state->renderWidth;
    state->screenHeight = state->renderHeight;
    state->hitWidth = state->renderWidth;
    state->hitHeight = state->renderHeight;
    state->uiOriginX = (state->renderWidth - DesignWidth) / 2;
    state->uiOriginY = (state->renderHeight - DesignHeight) / 2;
    state->rgb565PitchBytes = state->renderWidth * BytesPerPixel;
    state->framebufferBytes = (uint32_t)state->rgb565PitchBytes *
        (uint32_t)state->renderHeight;
    state->viewportHeight = state->renderHeight;
    state->displayRectangle.left = 0;
    state->displayRectangle.top = 0;
    state->displayRectangle.right = state->renderWidth;
    state->displayRectangle.bottom = state->renderHeight;

    adjusted = state->displayRectangle;
    /* The native reads the window styles and menu after the size cells,
       in this order (0x004CFE56..0x004CFE84). */
    extendedStyle = (uint32_t)operations->getWindowLong(
        operations->userData, state->mainWindow,
        WindowExtendedStyleIndex);
    menu = operations->getWindowMenu(operations->userData,
        state->mainWindow);
    style = (uint32_t)operations->getWindowLong(operations->userData,
        state->mainWindow, WindowStyleIndex);
    (void)operations->adjustWindowRect(operations->userData, &adjusted,
        style, menu != NULL, extendedStyle);
    state->windowOffsetX = (state->desktopWidth - state->renderWidth) / 2;
    state->windowOffsetY = (state->desktopHeight - state->renderHeight) / 2;

    (void)operations->setWindowPosition(operations->userData,
        state->mainWindow, WindowZOrderTop, 0, 0,
        adjusted.right - adjusted.left, adjusted.bottom - adjusted.top,
        WindowSizeFlags);
    (void)operations->setWindowPosition(operations->userData,
        state->mainWindow, WindowZOrderNotTopmost, 0, 0, 0, 0,
        WindowZOrderFlags);
    operations->updateWindow(operations->userData, state->mainWindow);
    operations->setFocus(operations->userData, state->mainWindow);
}
