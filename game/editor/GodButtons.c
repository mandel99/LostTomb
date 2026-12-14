#include "editor/GodButtons.h"

void EditorToggleTempleComplex(EditorGodState *state)
{
    const int32_t god = state->buttonParameter;
    if (state->godStatus[god] == 0) {
        state->templeComplex[god] = 0;
        *state->redrawRequested = 1;
        return;
    }

    const uint16_t current = state->templeComplex[god];
    if (current == 1) {
        state->templeComplex[god] = 0;
        *state->redrawRequested = 1;
        return;
    }
    if (current == 0) state->templeComplex[god] = 1;
    *state->redrawRequested = 1;
}

void EditorNextGodStatus(EditorGodState *state)
{
    const int32_t god = state->buttonParameter;
    state->godStatus[god] = (uint16_t)(state->godStatus[god] + 1u);
    if ((int16_t)state->godStatus[god] > 2) state->godStatus[god] = 0;
    if (state->godStatus[god] == 0) state->templeComplex[god] = 0;
    *state->redrawRequested = 1;
}
