/* Scenario editor gods window. */
#include "ui/EditorGodsWindow.h"
#include "religion/GodIds.h"

_Static_assert(sizeof(EditorGodsButton) == 0x1c, "native generic button stride");

void EditorGodsWindowDraw(const EditorGodsState *s,
    const EditorGodsOperations *o)
{
    const int32_t x = *s->originX;
    int32_t y = *s->originY;
    const int32_t ox = *s->originX, oy = *s->originY;

    o->panel(o->userData, x, y, 0x15, 0x0e);
    o->text(o->userData, 0x2c, 0xa4, x + 10, y + 10, *s->fontTitle, 0, ox, oy);
    o->centered(o->userData, 0x0d, 3, x, y + 200, 0x150, *s->fontNormal, 0, ox, oy);
    o->text(o->userData, 0x2c, 0xae, x + 0x14, y + 0x2e, *s->fontNormal, 0, ox, oy);
    o->text(o->userData, 0x2c, 0xaf, x + 0x84, y + 0x2e, *s->fontNormal, 0, ox, oy);
    o->text(o->userData, 0x2c, 0xb0, x + 0xc5, y + 0x2e, *s->fontNormal, 0, ox, oy);
    y += 0x46;
    for (int32_t god = Osiris; god < GodCount; ++god, y += 0x18) {
        const int32_t font = *s->fontNormal;
        o->text(o->userData, 0x9d, god, x + 0x14, y, *s->fontLabel, 0, ox, oy);
        o->border(o->userData, 1, &s->enabledButtons[god], *s->focus == god + 1, 0, 0);
        o->buttonText(o->userData, 0xbb, s->godsEnabled[god], &s->enabledButtons[god],
            font, 0, 4, 4, ox, oy);
        o->border(o->userData, 1, &s->knownButtons[god], *s->focus == god + 0x0b, 0, 0);
        o->buttonText(o->userData, 0x12, s->godsKnown[god], &s->knownButtons[god],
            font, 0, 4, 4, ox, oy);
    }
}
