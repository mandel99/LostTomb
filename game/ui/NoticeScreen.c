/* Full-screen notice with a centred background. */
#include "ui/NoticeScreen.h"

void NoticeScreenDraw(const NoticeScreenState *s,
    const NoticeScreenOperations *o)
{
    *s->panelX = *s->originX + 0x60;
    *s->panelY = *s->originY + 0xa0;
    *s->backgroundX = (0x400 - *s->screenWidth) / 2;
    *s->backgroundY = (0x300 - *s->screenHeight) / 2;
    *s->backgroundWidth = *s->screenWidth;
    *s->backgroundHeight = *s->screenHeight;
    o->image(o->userData, *s->backgroundImage, 0, 0);
    o->panel(o->userData, *s->panelX, *s->panelY, 0x1c, 10);
    o->centered(o->userData, 0x3e, 8, *s->panelX + 0x20, *s->panelY + 0x18, 0x180,
        *s->fontTitle, 0);
    o->wrapped(o->userData, 0x3e, 9, *s->panelX + 0x20, *s->panelY + 0x50, 0x180,
        *s->fontNormal, 0);
}
