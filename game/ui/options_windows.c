/* Display, game, difficulty, speed and sound option windows. */
#include "pharaoh/ui/options_windows.h"

enum { COLOR_FOCUSED = 0xfac1, COLOR_PLAIN = 0x02bf, REDRAW_TICKS = 0x32, PERCENT_PREFIX = 0x40 };

#define OX (*s->origin_x)
#define OY (*s->origin_y)

static int32_t label_type(const PharaohOptionsWindowState *s, int32_t item)
{
    return *s->focus != item ? 2 : 1;
}

static uint16_t item_color(const PharaohOptionsWindowState *s, int32_t item)
{
    return *s->focus == item ? COLOR_FOCUSED : COLOR_PLAIN;
}

static void label(const PharaohOptionsWindowState *s, const PharaohOptionsWindowOperations *o,
    int32_t id, int32_t x, int32_t y, int32_t width, int32_t item)
{
    o->label(o->user_data, id, OX + x, OY + y, width, 0, label_type(s, item), OX, OY);
}

static void centered(const PharaohOptionsWindowState *s, const PharaohOptionsWindowOperations *o,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width, int32_t font,
    uint16_t color)
{
    o->centered(o->user_data, group, entry, OX + x, OY + y, width, font, color, OX, OY);
}

static void text(const PharaohOptionsWindowState *s, const PharaohOptionsWindowOperations *o,
    int32_t group, int32_t entry, int32_t x, int32_t y)
{
    o->text(o->user_data, group, entry, OX + x, OY + y, *s->font_normal, 0, OX, OY);
}

static void percent(const PharaohOptionsWindowState *s, const PharaohOptionsWindowOperations *o,
    int32_t value, int32_t x, int32_t y)
{
    o->number(o->user_data, value, PERCENT_PREFIX, s->percent_suffix, OX + x, OY + y,
        *s->font_normal, 0, OX, OY);
}

/* 0x00531190 */
void pharaoh_display_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o)
{
    const int32_t font = *s->font_normal;

    o->panel(o->user_data, OX + 0x60, OY + 0x50, 0x12, 0x0c);
    for (int32_t i = 0; i < 5; ++i) {
        label(s, o, 2, 0x80, 0x88 + i * 0x18, 0x0e, i + 1);
    }
    centered(s, o, 0x2a, 0, 0x80, 0x5e, 0xe0, *s->font_title, 0);
    centered(s, o, 0x2a, *s->fullscreen == 0 ? 1 : 2, 0x80, 0x8c, 0xe0, font, item_color(s, 1));
    for (int32_t i = 2; i <= 5; ++i) {
        centered(s, o, 0x2a, i + 1, 0x80, 0x8c + (i - 1) * 0x18, 0xe0, font, item_color(s, i));
    }
    o->reset_clip(o->user_data);
    *s->display_redraw = REDRAW_TICKS;
}

/* 0x00531480: 14 option labels; enabled flags (bits 1..12 of 0x006DE510) use
   the highlight font. */
void pharaoh_game_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o)
{
    static const int16_t label_y[14] = {
        0x74, 0x8c, 0xa4, 0xbc, 0xd4, 0xec, 0x104, 0x11c, 0x134, 0x14c, 0x164, 0x17c,
        0x1ac, 0x1c4
    };

    o->panel(o->user_data, OX + 0x20, OY + 0x26, 0x1a, 0x1c);
    for (int32_t i = 0; i < 14; ++i) {
        label(s, o, 0x0f, 0x80, label_y[i], 0x0e, i + 1);
    }
    centered(s, o, 0x136, 0, 0x30, 0x3c, 0x180, *s->font_title, 0);
    centered(s, o, 0x136, 1, 0x30, 0x5f, 0x180, *s->font_normal, 0);
    for (int32_t i = 0; i < 12; ++i) {
        const int32_t font = (*s->game_option_flags & (2u << i)) != 0 ?
            *s->font_highlight : *s->font_normal;
        centered(s, o, 0x136, i + 2, 0x80, 0x78 + i * 0x18, 0xe0, font, 0);
    }
    centered(s, o, 0x136, 0x0e, 0x80, 0x1b0, 0xe0, *s->font_normal, 0);
    centered(s, o, 0x136, 0x0f, 0x80, 0x1c8, 0xe0, *s->font_normal, 0);
    *s->game_redraw = REDRAW_TICKS;
}

/* 0x00531BE0 */
void pharaoh_difficulty_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o)
{
    o->panel(o->user_data, OX + 0x30, OY + 0x50, 0x18, 0x0c);
    centered(s, o, 0x99, 0, 0x30, 0x5e, 0x180, *s->font_title, 0);
    centered(s, o, 0x99, *s->difficulty + 1, 0x50, 0xae, 0xe0, *s->font_normal, 0);
    o->square_buttons(o->user_data, OX + 0x120, OY + 0x70, s->difficulty_arrows, 2);
    centered(s, o, 0x99, 8, 0x30, 0xf6, 0x180, *s->font_normal, 0);
}

/* 0x00531CC0 */
void pharaoh_speed_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o)
{
    const int32_t font = *s->font_normal;

    o->panel(o->user_data, OX + 0x60, OY + 0x50, 0x12, 0x0e);
    label(s, o, 4, 0x90, 0xe8, 0x0c, 1);
    label(s, o, 4, 0x90, 0x106, 0x0c, 2);
    centered(s, o, 0x2d, 0, 0x80, 0x5c, 0xe0, *s->font_title, 0);
    centered(s, o, 0x2d, 4, 0x80, 0xec, 0xe0, font, item_color(s, 1));
    centered(s, o, 0x2d, 1, 0x80, 0x10a, 0xe0, font, item_color(s, 2));
    text(s, o, 0x2d, 2, 0x90, 0x92);
    percent(s, o, *s->game_speed, 0x128, 0x92);
    text(s, o, 0x2d, 3, 0x90, 0xb6);
    percent(s, o, *s->scroll_speed, 0x128, 0xb6);
    o->reset_clip(o->user_data);
    *s->speed_redraw = REDRAW_TICKS;
}

/* 0x00531EF0 */
void pharaoh_sound_options_draw(const PharaohOptionsWindowState *s,
    const PharaohOptionsWindowOperations *o)
{
    const int32_t font = *s->font_normal;

    o->panel(o->user_data, OX + 0x30, OY + 0x50, 0x18, 0x12);
    for (int32_t i = 0; i < 4; ++i) {
        label(s, o, 3, 0x40, 0xa2 + i * 0x1e, 0x0e, i + 1);
    }
    label(s, o, 3, 0x90, 0x128, 0x0c, 5);
    label(s, o, 3, 0x90, 0x146, 0x0c, 6);
    centered(s, o, 0x2e, 0, 0x60, 0x5c, 0x120, *s->font_title, 0);
    centered(s, o, 0x2e, 0x0c, 0x80, 300, 0xe0, font, item_color(s, 5));
    centered(s, o, 0x2e, 9, 0x80, 0x14a, 0xe0, font, item_color(s, 6));
    text(s, o, 0x2e, 10, 0x70, 0x8e);
    text(s, o, 0x2e, 0x0b, 0x150, 0x8e);
    centered(s, o, 0x2e, (*s->music_on != 0) + 1, 0x40, 0xa6, 0xe0, font, 0);
    percent(s, o, *s->music_volume, 0x172, 0xa6);
    centered(s, o, 0x2e, (*s->speech_on != 0) + 3, 0x40, 0xc4, 0xe0, font, 0);
    percent(s, o, *s->speech_volume, 0x172, 0xc4);
    centered(s, o, 0x2e, (*s->effects_on != 0) + 5, 0x40, 0xe2, 0xe0, font, 0);
    percent(s, o, *s->effects_volume, 0x172, 0xe2);
    centered(s, o, 0x2e, (*s->city_sounds_on != 0) + 7, 0x40, 0x100, 0xe0, font, 0);
    percent(s, o, *s->city_volume, 0x172, 0x100);
    o->reset_clip(o->user_data);
    *s->sound_redraw = REDRAW_TICKS;
}
