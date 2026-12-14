#include "runtime/GraphicsStartup.h"

#include <stdio.h>

static const char directDrawDisabled[] =
    "ERR:GFX DirectDraw not enabled.";
static const char directDrawEnabled[] = "OK :GFX DirectDraw enabled.";
static const char flippingSurfacesFailed[] =
    "ERR:GFX couldn't create flipping surface.";
static const char fallbackModeAttempt[] =
    "ERR:Trying default display mode";
static const char oldDisplayFormat[] =
    "Old res=%d,%d; Color mode=%d";
static const char frontBufferFormat[] = "Front Buffer: %x\n";
static const char backBufferFormat[] = "Back Buffer:  %x\n";

int32_t GraphicsDeviceInitialize(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations)
{
    char oldDisplayMessage[100];
    int32_t result = GraphicsEnableDirectDraw(state, operations);

    if (result != 1) {
        operations->reportStatus(operations->userData,
            directDrawDisabled, 0, 0);
        return 0;
    }
    operations->reportStatus(operations->userData,
        directDrawEnabled, 0, 0);

    result = GraphicsSurfacesCreate(state, operations);
    if (result != 1) {
        operations->reportStatus(operations->userData,
            flippingSurfacesFailed, 0, 0);
        operations->reportStatus(operations->userData,
            fallbackModeAttempt, 0, 0);
        (void)GraphicsResourcesRelease(state, operations, 1);
        state->displayModeSelection = state->previousDisplayMode;
        state->colorModeSelection = state->previousColorMode;
        /* The native fallback only selects the render size (0x004CFD60)
           and reports the render size 0x00E38DB0/0x00E38DAC with the pixel
           format selection 0x00E92DFC. */
        GraphicsDisplaySizeSelect(state,
            state->previousDisplayMode);
        (void)snprintf(oldDisplayMessage, sizeof(oldDisplayMessage),
            oldDisplayFormat, state->renderWidth, state->renderHeight,
            state->surfacePixelFormatSelection);
        operations->reportStatus(operations->userData,
            oldDisplayMessage, 0, 0);

        result = GraphicsEnableDirectDraw(state, operations);
        if (result == 1) {
            result = GraphicsSurfacesCreate(state, operations);
        }
        if (result != 1) {
            (void)GraphicsResourcesRelease(state, operations, 1);
            return 0;
        }
    }

    (void)GraphicsSurfaceContextInitialize(&state->surfaceContext,
        state->primarySurface, state->backBufferSurface, operations);
    operations->outputSurfaceDebug(operations->userData,
        frontBufferFormat, state->primarySurface);
    operations->outputSurfaceDebug(operations->userData,
        backBufferFormat, state->backBufferSurface);
    state->previousDisplayMode = state->displayModeSelection;
    state->previousColorMode = state->colorModeSelection;
    state->modeStatusByte = 0;
    return 1;
}
