/* Construction/editor drag tracking. */
#include "editor/EditorDragApply.h"
#include "building/BuildingTypeIds.h"

void EditorDragApply(const EditorDragApplyState *s,
    const EditorDragApplyOperations *o)
{
    int32_t tool;

    if (*s->dragging == 0 || *s->cursorCell == 0) {
        return;
    }
    *s->dragMoved = 1;
    if (*s->anchorLocked == 0) {
        *s->endCell = *s->cursorCell;
        *s->endY = *s->cursorY;
        *s->endX = *s->cursorX;
    }
    tool = *s->tool;
    if (*s->editorActive == 0 || tool == Road || tool == NativeHut || tool == NativeMeeting || tool == NativeCrops) {
        o->preview(o->userData, *s->startX, *s->startY, *s->endX, *s->endY, tool);
        return;
    }
    o->paint(o->userData, *s->endX, *s->endY);
}
