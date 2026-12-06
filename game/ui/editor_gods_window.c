/* Scenario editor gods window. */
#include "pharaoh/ui/editor_gods_window.h"

_Static_assert(sizeof(PharaohEditorGodsButton) == 0x1c, "native generic button stride");

void pharaoh_editor_gods_window_draw(const PharaohEditorGodsState *s,
    const PharaohEditorGodsOperations *o)
{
    const int32_t x = *s->origin_x;
    int32_t y = *s->origin_y;
    const int32_t ox = *s->origin_x, oy = *s->origin_y;

    o->panel(o->user_data, x, y, 0x15, 0x0e);
    o->text(o->user_data, 0x2c, 0xa4, x + 10, y + 10, *s->font_title, 0, ox, oy);
    o->centered(o->user_data, 0x0d, 3, x, y + 200, 0x150, *s->font_normal, 0, ox, oy);
    o->text(o->user_data, 0x2c, 0xae, x + 0x14, y + 0x2e, *s->font_normal, 0, ox, oy);
    o->text(o->user_data, 0x2c, 0xaf, x + 0x84, y + 0x2e, *s->font_normal, 0, ox, oy);
    o->text(o->user_data, 0x2c, 0xb0, x + 0xc5, y + 0x2e, *s->font_normal, 0, ox, oy);
    y += 0x46;
    for (int32_t god = 0; god < 5; ++god, y += 0x18) {
        const int32_t font = *s->font_normal;
        o->text(o->user_data, 0x9d, god, x + 0x14, y, *s->font_label, 0, ox, oy);
        o->border(o->user_data, 1, &s->enabled_buttons[god], *s->focus == god + 1, 0, 0);
        o->button_text(o->user_data, 0xbb, s->gods_enabled[god], &s->enabled_buttons[god],
            font, 0, 4, 4, ox, oy);
        o->border(o->user_data, 1, &s->known_buttons[god], *s->focus == god + 0x0b, 0, 0);
        o->button_text(o->user_data, 0x12, s->gods_known[god], &s->known_buttons[god],
            font, 0, 4, 4, ox, oy);
    }
}
