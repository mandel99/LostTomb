#include "pharaoh/runtime/crt_message_box_live.h"
int32_t pharaoh_crt_message_box(const PharaohCrtMessageBoxContext *c,const char *text,const char *caption,uint32_t flags)
{
    if (!*c->message_box) {
        /* Names verified in the PE at 0x00570BF8/BEC/BDC/BC8. */
        void *module = c->load_library(c->user_data,"user32.dll");
        if (!module) return 0;
        *c->message_box = (PharaohMessageBoxProc)c->get_proc(c->user_data,module,"MessageBoxA");
        if (!*c->message_box) return 0;
        *c->active_window = (PharaohActiveWindowProc)c->get_proc(c->user_data,module,"GetActiveWindow");
        *c->last_popup = (PharaohLastPopupProc)c->get_proc(c->user_data,module,"GetLastActivePopup");
    }
    void *window = 0;
    const PharaohActiveWindowProc active = *c->active_window;
    if (active) {
        window = active();
        if (window) {
            const PharaohLastPopupProc popup = *c->last_popup;
            if (popup) window = popup(window);
        }
    }
    return (*c->message_box)(window,text,caption,flags);
}
