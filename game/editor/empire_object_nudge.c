#include "pharaoh/editor/empire_object_nudge.h"

enum {
    PHARAOH_WINDOW_EDITOR_EMPIRE = 0x15,
    PHARAOH_EMPIRE_EDITOR_EDIT_OBJECTS = 2
};

/* Complete C translation of Pharaoh.exe 0x00407C10. */
void pharaoh_editor_empire_nudge_object(PharaohEmpireObjectNudgeState *state,
    int32_t direction, int16_t amount)
{
    PharaohEmpireObjectPosition *object;
    int16_t *x;
    int16_t *y;
    if (state->current_window != PHARAOH_WINDOW_EDITOR_EMPIRE ||
        state->editor_mode != PHARAOH_EMPIRE_EDITOR_EDIT_OBJECTS) return;
    object = &state->objects[state->selected_object];
    if (object->in_use == 0) return;
    x = state->expanded_layout != 0 ? &object->expanded_x : &object->x;
    y = state->expanded_layout != 0 ? &object->expanded_y : &object->y;
    if (direction == 0) *y = (int16_t)(*y - amount);
    else if (direction == 2) *x = (int16_t)(*x + amount);
    else if (direction == 4) *y = (int16_t)(*y + amount);
    else if (direction == 6) *x = (int16_t)(*x - amount);
    state->route_dragging = 0;
}
