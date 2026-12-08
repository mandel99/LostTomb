#ifndef PHARAOH_RUNTIME_FRAME_GATE_H
#define PHARAOH_RUNTIME_FRAME_GATE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct PharaohFrameGateState {
    void *const *front_surface;     /* 0x00E39178 */
    void *const *back_surface;      /* 0x00E39174 */
    const uint8_t *quit_requested;  /* 0x00D3B43D */
} PharaohFrameGateState;

typedef struct PharaohFrameGateHooks {
    void *context;
    /* IDirectDrawSurface::IsLost (vtable slot 0x60) on the surface. */
    int32_t (*surface_is_lost)(void *surface);
    int32_t (*restore_surfaces)(void *context);     /* 0x004CFFE0 */
    void (*pause_game)(void *context);              /* 0x004CFF90 */
    void (*dispatch_frame)(void *context);          /* 0x004D6B60 */
} PharaohFrameGateHooks;

/* Original address 0x004143C0. Returns true only when a frame was dispatched. */
bool pharaoh_frame_gate_run(
    const PharaohFrameGateState *state,
    const PharaohFrameGateHooks *hooks);

#endif
