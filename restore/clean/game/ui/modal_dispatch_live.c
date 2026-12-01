#include "pharaoh/ui/modal_dispatch_live.h"
/* 0x00538C80 */
uint32_t pharaoh_ui_modal_dispatch(const PharaohModalDispatchContext *c,
                                    uint32_t title, uint32_t body, uint32_t flags)
{
    uint32_t result;
    (void)pharaoh_mouse_update(c->mouse,c->mouse_ops,c->sound,c->sound_ops);
    pharaoh_screen_background_dispatch(c->background,0);
    result = c->dialog(title,body,flags);
    c->dispatch_input();
    pharaoh_graphics_refresh_screen(c->graphics,c->graphics_ops,0);
    pharaoh_input_transient_reset(c->input);
    pharaoh_cursor_select(c->window,c->cursor_ops,0);
    return result;
}
