#include "runtime/GraphicsStartup.h"

#include <stddef.h>

const char graphicsBeginErrorMessage[] = "ERR:gfxBegin failed.";
const char graphicsDeviceReleasedMessage[] = "OK :DD Released.";

/* Complete C translation of the CRect constructor at Pharaoh.exe 0x004E5120. */
GraphicsWindowRect *GraphicsWindowRectInitialize(
    GraphicsWindowRect *rectangle, int32_t left, int32_t top,
    int32_t right, int32_t bottom)
{
    rectangle->left = left;
    rectangle->top = top;
    rectangle->right = right;
    rectangle->bottom = bottom;
    return rectangle;
}

static void ReleaseGraphicsInterface(
    const GraphicsStartupOperations *operations,
    void **interfacePointer)
{
    if (*interfacePointer != NULL) {
        (void)operations->releaseGraphicsInterface(operations->userData,
            *interfacePointer);
        *interfacePointer = NULL;
    }
}

int32_t GraphicsResourcesRelease(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    int32_t releaseDevice)
{
    ReleaseGraphicsInterface(operations, &state->graphicsClipper);
    ReleaseGraphicsInterface(operations, &state->backBufferSurface);
    ReleaseGraphicsInterface(operations, &state->primarySurface);
    state->backBufferPixels = NULL;

    if (releaseDevice != 0 && state->directDrawDevice != NULL) {
        ReleaseGraphicsInterface(operations,
            &state->directDrawDevice);
        operations->reportStatus(operations->userData,
            graphicsDeviceReleasedMessage, 0, 0);
    }
    return 1;
}

void GraphicsSessionRelease(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations,
    int32_t releaseDevice)
{
    if (state->graphicsInterface != NULL) {
        (void)operations->releaseGraphicsInterface(operations->userData,
            state->graphicsInterface);
        state->graphicsInterface = NULL;
    }

    if (state->displaySessionActive != 0) {
        (void)GraphicsResourcesRelease(state, operations,
            releaseDevice);
        state->displaySessionActive = 0;
    }
}

int32_t GraphicsSessionBegin(
    GraphicsStartupState *state,
    const GraphicsStartupOperations *operations)
{
    state->displayInitializationInProgress = UINT32_C(1);
    GraphicsSessionRelease(state, operations, 0);
    state->displaySessionActive =
        GraphicsDeviceInitialize(state, operations);

    if (state->displaySessionActive == 0) {
        operations->reportStatus(operations->userData,
            graphicsBeginErrorMessage, 0, 0);
        return 0;
    }

    (void)GraphicsSurfacesClear(state, operations);
    state->displayInitializationInProgress = 0;
    state->frameRenderingEnabled = UINT32_C(1);
    state->redrawRequested = UINT8_C(1);
    return 1;
}
