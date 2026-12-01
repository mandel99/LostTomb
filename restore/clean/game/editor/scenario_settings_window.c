/* Scenario editor settings window. */
#include "pharaoh/editor/scenario_settings_window.h"

static void button(const PharaohScenarioSettingsState *s, const PharaohScenarioSettingsOperations *o,
    int32_t x, int32_t y, int32_t w, int32_t item)
{
    o->border(o->user_data, 1, x, y, w, 0x1e, *s->focus == item);
}

void pharaoh_scenario_settings_draw(const PharaohScenarioSettingsState *s,
    const PharaohScenarioSettingsOperations *o)
{
    const int32_t x = *s->origin_x, y = *s->origin_y, font = *s->font_normal;
    const int32_t right = x + 0xd4;
    static const struct { int16_t y, group, entry, item; } rows[] = {
        { 0xec, 0x2c, 0xa4, 5 }, { 0x114, 0x2c, 0x2c, 6 }, { 0x13c, 0x2c, 0x2d, 7 },
        { 0x164, 0x2c, 0xb2, 8 }
    };

    o->panel(o->user_data, x, y + 0x1c, 0x1e, 0x19);
    o->cursor_reset(o->user_data);
    o->inner_panel(o->user_data, x + 0x6d, y + 0x28, 0x12, 2);
    o->raw_centered(o->user_data, s->scenario_name, x + 0x70, y + 0x32, 0x118, *s->font_input, 0);
    o->cursor(o->user_data, *s->text_cursor_x + x + 0x70, y + 0x32, 0xffff);
    button(s, o, right, y + 0x4c, 0xfa, 1);
    o->centered(o->user_data, 0x2c, 0x58, right, y + 0x55, 0xfa, font, 0);
    o->text(o->user_data, 0x2c, 0x4c, x + 0x20, y + 0x7d, font, 0);
    button(s, o, right, y + 0x74, 0xfa, 2);
    o->centered(o->user_data, 0x2c, (int32_t)(*s->climate & 0xffu) + 0x4d, right, y + 0x7d, 0xfa,
        font, 0);
    button(s, o, right, y + 0x9c, 0xfa, 3);
    o->centered(o->user_data, 0x2c, 0x5f, right, y + 0xa5, 0xfa, font, 0);
    button(s, o, x + 0x11, y + 0xc4, 0xaf, 9);
    o->centered(o->user_data, 0x2c, *s->open_play == 1 ? 0xe3 : 0x29, x + 0x13, y + 0xcd, 0xad,
        font, 0);
    button(s, o, right, y + 0xc4, 0xfa, 4);
    o->centered(o->user_data, 0x25, *s->start_year_entry, right, y + 0xcd, 0xfa, font, 0);
    for (int32_t i = 0; i < 4; ++i) {
        button(s, o, right, y + rows[i].y, 0xfa, rows[i].item);
        o->centered(o->user_data, rows[i].group, rows[i].entry, right, y + rows[i].y + 9, 0xfa,
            font, 0);
    }
    o->border(o->user_data, 1, x + 0x12, y + 0xee, 0xb8, 0x90, 0);
    if (*s->brief_image < 0x13) {
        o->image(o->user_data, *s->brief_image + *s->brief_images, x + 0x14, y + 0xf0);
        return;
    }
    o->image(o->user_data, *s->brief_image - 0x13 + *s->brief_images_19, x + 0x14, y + 0xf0);
}
