#include "pharaoh/runtime/frame_gate.h"

#include <stddef.h>

enum { FRAME_GATE_SURFACE_LOST = (int32_t)0x887601C2u };

bool pharaoh_frame_gate_run(
    const PharaohFrameGateState *state,
    const PharaohFrameGateHooks *hooks)
{
    bool surface_lost = false;

    if (*state->front_surface != NULL) {
        surface_lost = hooks->surface_is_lost(*state->front_surface) ==
            FRAME_GATE_SURFACE_LOST;
    }
    if (!surface_lost && *state->back_surface != NULL) {
        surface_lost = hooks->surface_is_lost(*state->back_surface) ==
            FRAME_GATE_SURFACE_LOST;
    }

    if (surface_lost && hooks->restore_surfaces(hooks->context) == 0) {
        hooks->pause_game(hooks->context);
        return false;
    }

    if (*state->quit_requested == 1) {
        return false;
    }

    hooks->dispatch_frame(hooks->context);
    return true;
}
