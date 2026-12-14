#include "ui/ModalDispatchLive.h"
/* 0x00538C80 */
uint32_t UiModalDispatch(const ModalDispatchContext *c,
                                    uint32_t title, uint32_t body, uint32_t flags)
{
    uint32_t result;
    (void)MouseUpdate(c->mouse,c->mouseOps,c->sound,c->soundOps);
    ScreenBackgroundDispatch(c->background,0);
    result = c->dialog(title,body,flags);
    c->dispatchInput();
    GraphicsRefreshScreen(c->graphics,c->graphicsOps,0);
    InputTransientReset(c->input);
    CursorSelect(c->window,c->cursorOps,0);
    return result;
}
