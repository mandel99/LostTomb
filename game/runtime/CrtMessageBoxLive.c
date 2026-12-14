#include "runtime/CrtMessageBoxLive.h"
int32_t CrtMessageBox(const CrtMessageBoxContext *c,const char *text,const char *caption,uint32_t flags)
{
    if (!*c->messageBox) {
        /* Names verified in the PE at 0x00570BF8/BEC/BDC/BC8. */
        void *module = c->loadLibrary(c->userData,"user32.dll");
        if (!module) return 0;
        *c->messageBox = (MessageBoxProc)c->getProc(c->userData,module,"MessageBoxA");
        if (!*c->messageBox) return 0;
        *c->activeWindow = (ActiveWindowProc)c->getProc(c->userData,module,"GetActiveWindow");
        *c->lastPopup = (LastPopupProc)c->getProc(c->userData,module,"GetLastActivePopup");
    }
    void *window = 0;
    const ActiveWindowProc active = *c->activeWindow;
    if (active) {
        window = active();
        if (window) {
            const LastPopupProc popup = *c->lastPopup;
            if (popup) window = popup(window);
        }
    }
    return (*c->messageBox)(window,text,caption,flags);
}
