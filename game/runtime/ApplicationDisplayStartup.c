#include "runtime/ApplicationDisplayStartup.h"

enum {
    DesktopMetricWidth = 0,
    DesktopMetricHeight = 1
};

void ApplicationDisplayPrepare(
    ApplicationDisplayStartupContext *startup, int32_t settingsDisplayMode)
{
    GraphicsStartupState *state = startup->graphics;
    const GraphicsStartupOperations *operations =
        startup->graphicsOperations;

    InitialWindowGeometry(settingsDisplayMode,
        &startup->geometry);
    state->displayModeSelection = startup->geometry.displayMode;
    state->screenWidth = startup->geometry.viewportWidth;
    state->screenHeight = startup->geometry.viewportHeight;
    state->renderWidth = startup->geometry.viewportWidth;
    state->renderHeight = startup->geometry.viewportHeight;
    state->uiOriginX = startup->geometry.uiOriginX;
    state->uiOriginY = startup->geometry.uiOriginY;
    state->rgb565PitchBytes = startup->geometry.rgb565PitchBytes;
    state->framebufferBytes = startup->geometry.framebufferBytes;
    state->viewportHeight = startup->geometry.viewportHeight;
    state->hitWidth = startup->geometry.hitWidth;
    state->hitHeight = startup->geometry.hitHeight;
    state->displayRectangle.left = 0;
    state->displayRectangle.top = 0;
    state->displayRectangle.right = startup->geometry.viewportWidth;
    state->displayRectangle.bottom = startup->geometry.viewportHeight;
    state->modeStatusByte = startup->geometry.displayModeStatus;
    state->desktopWidth = operations->getSystemMetric(
        operations->userData, DesktopMetricWidth);
    state->desktopHeight = operations->getSystemMetric(
        operations->userData, DesktopMetricHeight);
}

int32_t ApplicationDisplayBeginSession(
    ApplicationDisplayStartupContext *startup)
{
    return GraphicsSessionBegin(startup->graphics,
        startup->graphicsOperations);
}

int32_t ApplicationDisplayStartup(
    ApplicationDisplayStartupContext *startup, int32_t settingsDisplayMode)
{
    ApplicationDisplayPrepare(startup, settingsDisplayMode);
    return ApplicationDisplayBeginSession(startup);
}
