/* Scenario editor event list window. */
#include "editor/EventListWindow.h"

#include "runtime/FormatUnbounded.h"

_Static_assert(sizeof(EditorButtonRect) == 0x1c, "native generic button stride");

void EventListWindowDraw(const EventListWindowState *s,
    const EventListWindowOperations *o)
{
    char line[100];

    o->panel(o->userData, *s->originX, *s->originY, 0x28, 0x1b);
    *s->mouseHandled = 1;
    o->border(o->userData, 1, s->newButton, *s->focus == 0x0d, 0, 0);
    o->buttonText(o->userData, 0x2c, 0x60, s->newButton, *s->fontNormal, 0, 4, 4);
    o->border(o->userData, 1, s->deleteButton, *s->focus == 0x0e, 0, 0);
    o->buttonText(o->userData, 0x2c, 0x61, s->deleteButton, *s->fontNormal, 0, 4, 4);
    for (int32_t row = 1; row <= 12; ++row) {
        const EditorButtonRect *b = &s->rows[row - 1];
        const int32_t index = *s->scroll + row - 1;
        const ScenarioEvent *e;
        int32_t font;
        const char *type;
        if (index < 0 || index >= *s->eventCount) {
            continue;
        }
        e = &s->events[index];
        font = *s->selectedId == e->id ? *s->fontSelected : *s->fontDim;
        type = o->typeName(o->userData, e->type);
        FormatUnbounded(line, "%2d %s %s", (int32_t)e->id, type, o->summary(o->userData, e));
        o->border(o->userData, 1, b, *s->focus == row, 0, 0);
        o->text(o->userData, line, b->x + 4 + *s->originX, b->y + 4 + *s->originY, font, 0);
    }
    o->imageButtons(o->userData, *s->originX, *s->originY, 2);
    o->scrollDot(o->userData);
}
