/* Popup message window: text group 5 with optional image buttons. */
#include "pharaoh/ui/popup_message.h"

enum { GROUP = 5, WIDTH = 0x1e0, WRAP_WIDTH = 0x1a4 };

/* 0x00425570: the body is centred when it fits in 420 pixels, else wrapped. */
void pharaoh_popup_message_draw_background(const PharaohPopupMessageState *s,
    const PharaohPopupMessageOperations *o)
{
    const int32_t x = *s->x, y = *s->y, entry = *s->text_id + 1;

    o->panel(o->user_data, x, y, 0x1e, 10);
    o->centered(o->user_data, GROUP, *s->text_id, x, y + 0x14, WIDTH, *s->font_title, 0);
    if (o->text_width(o->user_data, GROUP, entry, *s->font_normal) < WRAP_WIDTH) {
        o->centered(o->user_data, GROUP, entry, *s->x, *s->y + 0x3c, WIDTH, *s->font_normal, 0);
        return;
    }
    o->wrapped(o->user_data, GROUP, entry, *s->x + 0x1e, *s->y + 0x3c, WRAP_WIDTH,
        *s->font_normal, 0);
}

/* 0x00425640: without buttons a "click to continue" line is shown. */
void pharaoh_popup_message_draw_foreground(const PharaohPopupMessageState *s,
    const PharaohPopupMessageOperations *o)
{
    if (*s->button_count == 0) {
        o->centered(o->user_data, 0x0d, 1, *s->x, *s->y + 0x80, WIDTH, *s->font_normal, 0);
        return;
    }
    o->buttons_draw(o->user_data, *s->x, *s->y, s->buttons, *s->button_count);
}

/* 0x00426530: a right click on a button-less popup closes it. */
void pharaoh_popup_message_handle_input(const PharaohPopupMessageState *s,
    const PharaohPopupMessageOperations *o)
{
    *s->mouse_handled = 1;
    if (o->buttons_mouse(o->user_data, *s->x, *s->y, s->buttons, *s->button_count) == 0 &&
            *s->button_count == 0 && *s->right_went_down != 0) {
        (*s->on_close)();
        *s->redraw_requested = 1;
        *s->current_window = *s->return_window;
    }
}
