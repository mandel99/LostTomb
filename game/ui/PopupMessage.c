/* Popup message window: text group 5 with optional image buttons. */
#include "ui/PopupMessage.h"

enum { GROUP = 5, Width = 0x1e0, WrapWidth = 0x1a4 };

/* 0x00425570: the body is centred when it fits in 420 pixels, else wrapped. */
void PopupMessageDrawBackground(const PopupMessageState *s,
    const PopupMessageOperations *o)
{
    const int32_t x = *s->x, y = *s->y, entry = *s->textId + 1;

    o->panel(o->userData, x, y, 0x1e, 10);
    o->centered(o->userData, GROUP, *s->textId, x, y + 0x14, Width, *s->fontTitle, 0);
    if (o->textWidth(o->userData, GROUP, entry, *s->fontNormal) < WrapWidth) {
        o->centered(o->userData, GROUP, entry, *s->x, *s->y + 0x3c, Width, *s->fontNormal, 0);
        return;
    }
    o->wrapped(o->userData, GROUP, entry, *s->x + 0x1e, *s->y + 0x3c, WrapWidth,
        *s->fontNormal, 0);
}

/* 0x00425640: without buttons a "click to continue" line is shown. */
void PopupMessageDrawForeground(const PopupMessageState *s,
    const PopupMessageOperations *o)
{
    if (*s->buttonCount == 0) {
        o->centered(o->userData, 0x0d, 1, *s->x, *s->y + 0x80, Width, *s->fontNormal, 0);
        return;
    }
    o->buttonsDraw(o->userData, *s->x, *s->y, s->buttons, *s->buttonCount);
}

/* 0x00426530: a right click on a button-less popup closes it. */
void PopupMessageHandleInput(const PopupMessageState *s,
    const PopupMessageOperations *o)
{
    *s->mouseHandled = 1;
    if (o->buttonsMouse(o->userData, *s->x, *s->y, s->buttons, *s->buttonCount) == 0 &&
            *s->buttonCount == 0 && *s->rightWentDown != 0) {
        (*s->onClose)();
        *s->redrawRequested = 1;
        *s->currentWindow = *s->returnWindow;
    }
}
