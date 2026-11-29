/* Message list window background. */
#include "pharaoh/ui/message_list_draw.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohMessageListLayout) == 0x20 &&
    offsetof(PharaohMessageListLayout, inner_x) == 0x0c &&
    offsetof(PharaohMessageListLayout, x) == 0x1c, "native message list layout block");

enum { GROUP = 0x3f, WHITE = 0xffff };

/* 0x004E1870 */
void pharaoh_message_list_draw_background(const PharaohMessageListState *s,
    const PharaohMessageListOperations *o)
{
    PharaohMessageListLayout *l = s->layout;

    l->y = *s->origin_y + 0x20;
    l->x = *s->origin_x;
    l->inner_x = *s->origin_x + 0x10;
    l->inner_y = *s->origin_y + 0x66;
    l->width_blocks = 0x1e;
    l->height_blocks = 0x16;
    l->inner_width_blocks = 0x1a;
    l->inner_height_blocks = 0x0d;
    o->city(o->user_data);
    o->panel(o->user_data, l->x, l->y, l->width_blocks, l->height_blocks);
    o->centered(o->user_data, GROUP, 0, l->x, l->y + 0x10, l->width_blocks << 4,
        *s->font_title, WHITE);
    o->inner_panel(o->user_data, l->inner_x, l->inner_y, l->inner_width_blocks,
        l->inner_height_blocks);
    if (*s->message_count < 1) {
        o->wrapped(o->user_data, GROUP, 1, l->inner_x + 0x10, l->inner_y + 0x50,
            (l->inner_width_blocks - 3) * 0x10, *s->font_empty, WHITE);
        return;
    }
    o->text(o->user_data, GROUP, 2, l->inner_x + 0x2a, l->inner_y - 0x12, *s->font_normal, 0);
    o->text(o->user_data, GROUP, 3, l->inner_x + 200, l->inner_y - 0x12, *s->font_normal, 0);
    o->wrapped(o->user_data, GROUP, 4, l->inner_x + 0x28,
        l->inner_height_blocks * 0x10 + 3 + l->inner_y, l->inner_width_blocks * 0x10 - 0x32,
        *s->font_normal, 0);
    o->centered(o->user_data, GROUP, 6, (l->width_blocks * 0x10) / 2 - 0x8c + l->x,
        l->height_blocks * 0x10 - 0x21 + l->y, 0x118, *s->font_normal, 0);
}
