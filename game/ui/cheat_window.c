/* Cheat prompt window. */
#include "pharaoh/ui/cheat_window.h"

/* 0x0041D210 */
void pharaoh_cheat_window_draw(const PharaohCheatWindowState *s,
    const PharaohCheatWindowOperations *o)
{
    const uint32_t focused = *s->focus == 1;

    o->panel(o->user_data, *s->origin_x + 10, *s->origin_y + 0xa0, 0x18, 8);
    o->border(o->user_data, 0, *s->origin_x + 0x32, *s->origin_y + 0xf6, 0x96, 0x1e, focused);
    o->text(o->user_data, 0xbf, 1, *s->origin_x + 0x37, *s->origin_y + 0x100, *s->font_normal,
        (uint16_t)focused);
    o->inner_panel(o->user_data, *s->origin_x + 0x2a, *s->origin_y + 0xd0, 0x14, 2);
    o->cursor_reset(o->user_data);
    o->raw_text(o->user_data, s->text, *s->origin_x + 0x3a, *s->origin_y + 0xd8, *s->font_input, 0);
    o->cursor(o->user_data, *s->origin_x + 0x3a, *s->origin_y + 0xd9, 0xffff);
}

/* 0x0041D310: Enter (or the OK button) enables cheats with warning 0xD9 the
   first time and submits the text. */
void pharaoh_cheat_window_handle_input(const PharaohCheatWindowState *s,
    const PharaohCheatWindowOperations *o)
{
    o->input_activate(o->user_data, 7);
    *s->focus = o->buttons_focus(o->user_data, *s->origin_x + 0x32, *s->origin_y + 0xf6);
    if (o->buttons_mouse(o->user_data, *s->origin_x + 0x32, *s->origin_y + 0xf6) != 0 ||
            *s->enter_pressed == 0) {
        return;
    }
    if (*s->cheats_enabled == 0) {
        o->warning(o->user_data, 0xd9);
    }
    *s->cheats_enabled = 1;
    o->submit(o->user_data);
}

/* 0x0041D3A0, the left action of the prompt's button 0x0057C560: turning
   cheats off shows warning 0xDA, then the prompt closes through the submit. */
void pharaoh_cheat_window_disable(const PharaohCheatWindowState *s,
    const PharaohCheatWindowOperations *o)
{
    if (*s->cheats_enabled != 0) {
        o->warning(o->user_data, 0xda);
    }
    *s->cheats_enabled = 0;
    o->submit(o->user_data);
}
