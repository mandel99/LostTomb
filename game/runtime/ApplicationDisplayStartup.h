#pragma once

#include "runtime/GraphicsStartup.h"
#include "runtime/WindowGeometry.h"

typedef struct ApplicationDisplayStartupContext {
    GraphicsStartupState *graphics;
    const GraphicsStartupOperations *graphicsOperations;
    InitialWindowGeometryContext geometry;
} ApplicationDisplayStartupContext;

/* Prepares native screen dimensions and desktop metrics before the window is
 * created, matching the order inside 0x004CF960. */
void ApplicationDisplayPrepare(
    ApplicationDisplayStartupContext *startup, int32_t settingsDisplayMode);

/* Enters the existing 0x004D0220 graphics-session owner after window creation. */
int32_t ApplicationDisplayBeginSession(
    ApplicationDisplayStartupContext *startup);

/* Convenience composition for callers whose window already exists. */
int32_t ApplicationDisplayStartup(
    ApplicationDisplayStartupContext *startup, int32_t settingsDisplayMode);
