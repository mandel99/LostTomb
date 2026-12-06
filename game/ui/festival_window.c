/* Festival window: god selection and festival size rows. */
#include "pharaoh/ui/festival_window.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohFestivalPlayer) == 0x49d8 &&
    offsetof(PharaohFestivalPlayer, treasury) == 0x0c &&
    offsetof(PharaohFestivalPlayer, selected_god) == 0x44f0 &&
    offsetof(PharaohFestivalPlayer, small_cost) == 0x4504 &&
    offsetof(PharaohFestivalPlayer, grand_unavailable) == 0x4514, "native festival player fields");

enum { GROUP = 0x3a, GODS = 5, AMOUNT_GROUP = 8, ROW_X = 0x84, ROW_WIDTH = 0x1ae, ROW_HEIGHT = 0x1a };

static PharaohFestivalPlayer *player(const PharaohFestivalWindowState *s)
{
    return &s->players[*s->current_player];
}

/* 0x00516080: five god portraits; a disabled god is greyed and, when selected,
   the selection moves on to the next god. */
void pharaoh_festival_window_draw_background(const PharaohFestivalWindowState *s,
    const PharaohFestivalWindowOperations *o)
{
    o->panel(o->user_data, 0x4e, 0x4e, 0x22, 0x14);
    for (int32_t god = 0, x = 100; x < 600; ++god, x += 100) {
        PharaohFestivalPlayer *p = player(s);
        if (s->gods_enabled[god] == 0) {
            if (god == p->selected_god) {
                ++p->selected_god;
            }
            o->image(o->user_data, *s->god_image_base + 0x10 + god, x, 0x7e);
            o->grey_rect(o->user_data, x + 5, 0x83, 0x48, 0x52, 0);
        } else if (god == p->selected_god) {
            o->border(o->user_data, 1, x - 4, 0x7a, 0x5a, 100, 1, *s->origin_x, *s->origin_y);
            o->image(o->user_data, *s->god_image_base + 0x15 + god, x, 0x7e);
        } else {
            o->image(o->user_data, *s->god_image_base + 0x10 + god, x, 0x7e);
        }
    }
    if (player(s)->selected_god < GODS) {
        o->centered(o->user_data, GROUP, player(s)->selected_god + 0x19, 0x4e, 0x5a, 0x220,
            *s->font_title, 0, *s->origin_x, *s->origin_y);
    }
    *s->text_width = 0;
    o->text(o->user_data, GROUP, player(s)->festival_size + 0x1e, 0xd2, 0x160,
        *s->font_normal, 0, *s->origin_x, *s->origin_y);
}

static void row(const PharaohFestivalWindowState *s, const PharaohFestivalWindowOperations *o,
    int32_t y, int32_t focus_item, int32_t entry)
{
    o->border(o->user_data, 1, ROW_X, y, ROW_WIDTH, ROW_HEIGHT, *s->focus == focus_item,
        *s->origin_x, *s->origin_y);
    *s->text_width = 0;
    o->text(o->user_data, GROUP, entry, 0x8c, y + 8, *s->font_normal, 0, *s->origin_x,
        *s->origin_y);
}

/* 0x00516210: small, large and grand festival rows with their costs; rows the
   treasury cannot pay for are greyed (all of them below -4999). */
void pharaoh_festival_window_draw_foreground(const PharaohFestivalWindowState *s,
    const PharaohFestivalWindowOperations *o)
{
    const int32_t font = *s->font_normal;
    int32_t text_end;
    const PharaohFestivalPlayer *p;

    row(s, o, 0xf6, 6, 0x1f);
    o->amount(o->user_data, AMOUNT_GROUP, 0, player(s)->small_cost, *s->text_width + 0x8c, 0xfe,
        font, 0);
    row(s, o, 0x114, 7, 0x20);
    o->amount(o->user_data, AMOUNT_GROUP, 0, player(s)->large_cost, *s->text_width + 0x8c, 0x11c,
        font, 0);
    row(s, o, 0x132, 8, 0x21);
    text_end = *s->text_width;
    o->amount(o->user_data, AMOUNT_GROUP, 0, player(s)->grand_cost, *s->text_width + 0x8c, 0x13a,
        font, 0);
    text_end += *s->text_width;
    *s->text_width = text_end;
    o->amount(o->user_data, AMOUNT_GROUP, 10, player(s)->grand_extra_amount, text_end + 0x96,
        0x13a, font, 0);
    *s->text_width += text_end;
    o->image(o->user_data, *s->coin_image_base + 0x0f, *s->text_width + 0x96, 0x135);
    p = player(s);
    if (p->treasury < -4999) {
        o->grey_rect(o->user_data, 0x86, 0xf8, 0x1aa, 0x16, 0);
        o->grey_rect(o->user_data, 0x86, 0x116, 0x1aa, 0x16, 0);
        o->grey_rect(o->user_data, 0x86, 0x134, 0x1aa, 0x16, 0);
        return;
    }
    if (p->treasury < p->small_cost) {
        o->grey_rect(o->user_data, 0x86, 0xf8, 0x1aa, 0x16, 0);
    }
    if (p->treasury < p->large_cost) {
        o->grey_rect(o->user_data, 0x86, 0x116, 0x1aa, 0x16, 0);
    }
    if (p->treasury < p->grand_cost || p->grand_unavailable != 0) {
        o->grey_rect(o->user_data, 0x86, 0x134, 0x1aa, 0x16, 0);
    }
}
