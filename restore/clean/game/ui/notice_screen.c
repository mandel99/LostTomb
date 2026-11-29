/* Full-screen notice with a centred background. */
#include "pharaoh/ui/notice_screen.h"

void pharaoh_notice_screen_draw(const PharaohNoticeScreenState *s,
    const PharaohNoticeScreenOperations *o)
{
    *s->panel_x = *s->origin_x + 0x60;
    *s->panel_y = *s->origin_y + 0xa0;
    *s->background_x = (0x400 - *s->screen_width) / 2;
    *s->background_y = (0x300 - *s->screen_height) / 2;
    *s->background_width = *s->screen_width;
    *s->background_height = *s->screen_height;
    o->image(o->user_data, *s->background_image, 0, 0);
    o->panel(o->user_data, *s->panel_x, *s->panel_y, 0x1c, 10);
    o->centered(o->user_data, 0x3e, 8, *s->panel_x + 0x20, *s->panel_y + 0x18, 0x180,
        *s->font_title, 0);
    o->wrapped(o->user_data, 0x3e, 9, *s->panel_x + 0x20, *s->panel_y + 0x50, 0x180,
        *s->font_normal, 0);
}
