#include "runtime/GraphicsStartup.h"

enum {
    GraphicsClearSurfaceFlags = 0x01000400,
    GraphicsClearBackSurfaceFailed = 1,
    GraphicsClearFrontSurfaceFailed = 2
};

static const char graphicsClearFailed[] =
    "ERR:DD Clearing Fill failed no:";

/* The native fills the front surface only after the back-surface fill
   succeeded (0x00426F9C); a failed fill reports which surface failed. */
int32_t GraphicsSurfacesClear(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations)
{
    int32_t failedSurface;

    operations->updateWindow(operations->userData, state->mainWindow);
    if (operations->fillSurface(operations->userData,
            state->backBufferSurface, GraphicsClearSurfaceFlags, 0) != 0) {
        failedSurface = GraphicsClearBackSurfaceFailed;
    } else if (operations->fillSurface(operations->userData,
            state->primarySurface, GraphicsClearSurfaceFlags, 0) != 0) {
        failedSurface = GraphicsClearFrontSurfaceFailed;
    } else {
        return 1;
    }

    operations->reportStatus(operations->userData,
        graphicsClearFailed, 0, failedSurface);
    return 0;
}
