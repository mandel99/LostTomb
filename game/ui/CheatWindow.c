/* Cheat prompt window. */
#include "ui/CheatWindow.h"

/* 0x0041D210 */
void CheatWindowDraw(const CheatWindowState *s,
    const CheatWindowOperations *o)
{
    const uint32_t focused = *s->focus == 1;

    o->panel(o->userData, *s->originX + 10, *s->originY + 0xa0, 0x18, 8);
    o->border(o->userData, 0, *s->originX + 0x32, *s->originY + 0xf6, 0x96, 0x1e, focused);
    o->text(o->userData, 0xbf, 1, *s->originX + 0x37, *s->originY + 0x100, *s->fontNormal,
        (uint16_t)focused);
    o->innerPanel(o->userData, *s->originX + 0x2a, *s->originY + 0xd0, 0x14, 2);
    o->cursorReset(o->userData);
    o->rawText(o->userData, s->text, *s->originX + 0x3a, *s->originY + 0xd8, *s->fontInput, 0);
    o->cursor(o->userData, *s->originX + 0x3a, *s->originY + 0xd9, 0xffff);
}

/* 0x0041D310: Enter (or the OK button) enables cheats with warning 0xD9 the
   first time and submits the text. */
void CheatWindowHandleInput(const CheatWindowState *s,
    const CheatWindowOperations *o)
{
    o->inputActivate(o->userData, 7);
    *s->focus = o->buttonsFocus(o->userData, *s->originX + 0x32, *s->originY + 0xf6);
    if (o->buttonsMouse(o->userData, *s->originX + 0x32, *s->originY + 0xf6) != 0 ||
            *s->enterPressed == 0) {
        return;
    }
    if (*s->cheatsEnabled == 0) {
        o->warning(o->userData, 0xd9);
    }
    *s->cheatsEnabled = 1;
    o->submit(o->userData);
}

/* 0x0041D3A0, the left action of the prompt's button 0x0057C560: turning
   cheats off shows warning 0xDA, then the prompt closes through the submit. */
void CheatWindowDisable(const CheatWindowState *s,
    const CheatWindowOperations *o)
{
    if (*s->cheatsEnabled != 0) {
        o->warning(o->userData, 0xda);
    }
    *s->cheatsEnabled = 0;
    o->submit(o->userData);
}
