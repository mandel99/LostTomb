/* Empire window frame and selected city title. */
#include "pharaoh/ui/empire_window_draw.h"

_Static_assert(sizeof(PharaohEmpireCityNameView) == 0x6a, "native city route view stride");

static void image(const PharaohEmpireWindowOperations *o, int32_t id, int32_t x, int32_t y)
{
    o->image(o->user_data, id, x, y);
}

/* 0x0052D630: three bottom bands of 70-pixel tiles, horizontal borders of
   86-pixel tiles at the top, above the panel and at the bottom, vertical borders,
   and six corner pieces; each run ends with a tile flush to the far edge. */
void pharaoh_empire_window_draw_border(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o)
{
    const int32_t w = *s->screen_width, h = *s->screen_height, base = *s->border_image_base;
    int32_t n, pos;

    for (n = w / 0x46, pos = 0; n > 0; --n, pos += 0x46) {
        image(o, base + 3, pos, h - 0x78);
        image(o, base + 3, pos, h - 0x50);
        image(o, base + 3, pos, h - 0x28);
    }
    image(o, base + 3, w - 0x46, h - 0x78);
    image(o, base + 3, w - 0x46, h - 0x50);
    image(o, base + 3, w - 0x46, h - 0x28);
    for (n = w / 0x56, pos = 0; n > 0; --n, pos += 0x56) {
        image(o, base + 1, pos, 0);
        image(o, base + 1, pos, h - 0x82);
        image(o, base + 1, pos, h - 0x10);
    }
    image(o, base + 1, w - 0x56, 0);
    image(o, base + 1, w - 0x56, h - 0x82);
    image(o, base + 1, w - 0x56, h - 0x10);
    for (n = h / 0x56, pos = 0x10; n > 0; --n, pos += 0x56) {
        image(o, base, 0, pos);
        image(o, base, w - 0x10, pos);
    }
    image(o, base, 0, h - 0x56);
    image(o, base, w - 0x10, h - 0x56);
    image(o, base + 2, 0, 0);
    image(o, base + 2, 0, h - 0x82);
    image(o, base + 2, 0, h - 0x10);
    image(o, base + 2, w - 0x10, 0);
    image(o, base + 2, w - 0x10, h - 0x82);
    image(o, base + 2, w - 0x10, h - 0x10);
}

/* 0x0052D940: outside the editor, a selected city object (type 1) shows the
   city name from group 0xC3 (0x15 for editor names). */
void pharaoh_empire_window_draw_city_name(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o)
{
    const int32_t selected = *s->selected_object;

    if (*s->editor_active == 1 || selected <= 0 || s->objects[selected - 1].type != 1) {
        return;
    }
    o->centered(o->user_data, *s->editor_names != 0 ? 0x15 : 0xc3,
        s->cities[*s->selected_city].name_id, (*s->screen_width - 0x14c) / 2,
        *s->screen_height - 0x76, 0x14c, *s->font_title, 0, *s->origin_x, *s->origin_y);
}

/* 0x0052DA40: the bottom panel shows the selected city's trade, the selected
   route, or the "click a city" hint. Type 3 objects tail-call the native no-op
   0x0051F780, which draws nothing. */
void pharaoh_empire_window_draw_info_panel(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o)
{
    const int32_t selected = *s->selected_object;

    if (selected < 1) {
        if (*s->selected_route >= 0) {
            o->route_info(o->user_data);
            return;
        }
        o->centered(o->user_data, 0x2f, 9, *s->origin_x, *s->screen_height - 0x4c, 0x280,
            *s->font_normal, 0, *s->origin_x, *s->origin_y);
        return;
    }
    if (s->objects[selected - 1].type == 1) {
        o->city_trade(o->user_data);
    }
}
