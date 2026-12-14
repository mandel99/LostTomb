#include "editor/EmpireObjectNudge.h"
#include "editor/EmpireEditorToolIds.h"
#include "ui/WindowIds.h"
#include "walker/WalkerMotionIds.h"

/* Complete C translation of Pharaoh.exe 0x00407C10. */
void EditorEmpireNudgeObject(EmpireObjectNudgeState *state,
    int32_t direction, int16_t amount)
{
    EmpireObjectPosition *object;
    int16_t *x;
    int16_t *y;
    if (state->currentWindow != WindowEditorEmpireMap ||
        state->empireTool != EmpireEditorToolObjectSelected) return;
    object = &state->objects[state->selectedObject];
    if (object->inUse == 0) return;
    x = state->expandedLayout != 0 ? &object->expandedX : &object->x;
    y = state->expandedLayout != 0 ? &object->expandedY : &object->y;
    if (direction == WalkerDirectionTop) *y = (int16_t)(*y - amount);
    else if (direction == WalkerDirectionRight) *x = (int16_t)(*x + amount);
    else if (direction == WalkerDirectionBottom) *y = (int16_t)(*y + amount);
    else if (direction == WalkerDirectionLeft) *x = (int16_t)(*x - amount);
    state->routeDragging = 0;
}
