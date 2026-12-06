/* Construction/editor drag tracking. */
#include "pharaoh/editor/editor_drag_apply.h"

void pharaoh_editor_drag_apply(const PharaohEditorDragApplyState *s,
    const PharaohEditorDragApplyOperations *o)
{
    int32_t tool;

    if (*s->dragging == 0 || *s->cursor_cell == 0) {
        return;
    }
    *s->drag_moved = 1;
    if (*s->anchor_locked == 0) {
        *s->end_cell = *s->cursor_cell;
        *s->end_y = *s->cursor_y;
        *s->end_x = *s->cursor_x;
    }
    tool = *s->tool;
    if (*s->editor_active == 0 || tool == 5 || tool == 0x58 || tool == 0x59 || tool == 0x5d) {
        o->preview(o->user_data, *s->start_x, *s->start_y, *s->end_x, *s->end_y, tool);
        return;
    }
    o->paint(o->user_data, *s->end_x, *s->end_y);
}
