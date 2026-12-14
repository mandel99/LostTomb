#include "runtime/WindowGeometry.h"
#include "runtime/DisplayModeIds.h"

enum {
    DesignWidth = 640,
    DesignHeight = 480,
    BytesPerPixel = 2,
    InitialModeStatus = 1
};

void InitialWindowGeometry(int32_t displayMode,
    InitialWindowGeometryContext *g)
{
    g->displayMode = displayMode;
    if (displayMode == DisplayMode800x600) {
        g->windowWidth = 800;
        g->windowHeight = 600;
        g->viewportWidth = 800;
    } else if (displayMode == DisplayMode1024x768) {
        g->windowWidth = 1024;
        g->windowHeight = 768;
        g->viewportWidth = 1024;
    } else {
        g->windowWidth = 640;
        g->windowHeight = 480;
        g->viewportWidth = 640;
    }
    g->uiOriginX = (g->windowWidth - DesignWidth) / 2;
    g->uiOriginY = (g->windowHeight - DesignHeight) / 2;
    g->rgb565PitchBytes = g->windowWidth * BytesPerPixel;
    g->framebufferBytes = (uint32_t)g->rgb565PitchBytes *
        (uint32_t)g->windowHeight;
    g->viewportHeight = g->windowHeight;
    g->hitWidth = g->windowWidth;
    g->hitHeight = g->windowHeight;
    g->displayModeStatus = InitialModeStatus;
}
