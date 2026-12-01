/* Scenario editor event list window. */
#include "pharaoh/editor/event_list_window.h"

#include "pharaoh/runtime/format_unbounded.h"

_Static_assert(sizeof(PharaohEditorButtonRect) == 0x1c, "native generic button stride");

void pharaoh_event_list_window_draw(const PharaohEventListWindowState *s,
    const PharaohEventListWindowOperations *o)
{
    char line[100];

    o->panel(o->user_data, *s->origin_x, *s->origin_y, 0x28, 0x1b);
    *s->mouse_handled = 1;
    o->border(o->user_data, 1, s->new_button, *s->focus == 0x0d, 0, 0);
    o->button_text(o->user_data, 0x2c, 0x60, s->new_button, *s->font_normal, 0, 4, 4);
    o->border(o->user_data, 1, s->delete_button, *s->focus == 0x0e, 0, 0);
    o->button_text(o->user_data, 0x2c, 0x61, s->delete_button, *s->font_normal, 0, 4, 4);
    for (int32_t row = 1; row <= 12; ++row) {
        const PharaohEditorButtonRect *b = &s->rows[row - 1];
        const int32_t index = *s->scroll + row - 1;
        const PharaohScenarioEvent *e;
        int32_t font;
        const char *type;
        if (index < 0 || index >= *s->event_count) {
            continue;
        }
        e = &s->events[index];
        font = *s->selected_id == e->id ? *s->font_selected : *s->font_dim;
        type = o->type_name(o->user_data, e->type);
        pharaoh_format_unbounded(line, "%2d %s %s", (int32_t)e->id, type, o->summary(o->user_data, e));
        o->border(o->user_data, 1, b, *s->focus == row, 0, 0);
        o->text(o->user_data, line, b->x + 4 + *s->origin_x, b->y + 4 + *s->origin_y, font, 0);
    }
    o->image_buttons(o->user_data, *s->origin_x, *s->origin_y, 2);
    o->scroll_dot(o->user_data);
}
