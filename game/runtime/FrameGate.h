#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct FrameGateState {
    void *const *frontSurface;     /* 0x00E39178 */
    void *const *backSurface;      /* 0x00E39174 */
    const uint8_t *quitRequested;  /* 0x00D3B43D */
} FrameGateState;

typedef struct FrameGateHooks {
    void *context;
    /* IDirectDrawSurface::IsLost (vtable slot 0x60) on the surface. */
    int32_t (*surfaceIsLost)(void *surface);
    int32_t (*restoreSurfaces)(void *context);     /* 0x004CFFE0 */
    void (*pauseGame)(void *context);              /* 0x004CFF90 */
    void (*dispatchFrame)(void *context);          /* 0x004D6B60 */
} FrameGateHooks;

/* Original address 0x004143C0. Returns true only when a frame was dispatched. */
bool FrameGateRun(
    const FrameGateState *state,
    const FrameGateHooks *hooks);
