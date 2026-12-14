/* Empire window frame and selected city title. */
#include "ui/EmpireWindowDraw.h"
#include "ui/WindowIds.h"
#include "events/EventQueries.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(EmpireCityNameView) == 0x6a, "native city route view stride");

static void Image(const EmpireWindowOperations *o, int32_t id, int32_t x, int32_t y)
{
    o->image(o->userData, id, x, y);
}

/* 0x0052D630: three bottom bands of 70-pixel tiles, horizontal borders of
   86-pixel tiles at the top, above the panel and at the bottom, vertical borders,
   and six corner pieces; each run ends with a tile flush to the far edge. */
void EmpireWindowDrawBorder(const EmpireWindowState *s,
    const EmpireWindowOperations *o)
{
    const int32_t w = *s->screenWidth, h = *s->screenHeight, base = *s->borderImageBase;
    int32_t n, pos;

    for (n = w / 0x46, pos = 0; n > 0; --n, pos += 0x46) {
        Image(o, base + 3, pos, h - 0x78);
        Image(o, base + 3, pos, h - 0x50);
        Image(o, base + 3, pos, h - 0x28);
    }
    Image(o, base + 3, w - 0x46, h - 0x78);
    Image(o, base + 3, w - 0x46, h - 0x50);
    Image(o, base + 3, w - 0x46, h - 0x28);
    for (n = w / 0x56, pos = 0; n > 0; --n, pos += 0x56) {
        Image(o, base + 1, pos, 0);
        Image(o, base + 1, pos, h - 0x82);
        Image(o, base + 1, pos, h - 0x10);
    }
    Image(o, base + 1, w - 0x56, 0);
    Image(o, base + 1, w - 0x56, h - 0x82);
    Image(o, base + 1, w - 0x56, h - 0x10);
    for (n = h / 0x56, pos = 0x10; n > 0; --n, pos += 0x56) {
        Image(o, base, 0, pos);
        Image(o, base, w - 0x10, pos);
    }
    Image(o, base, 0, h - 0x56);
    Image(o, base, w - 0x10, h - 0x56);
    Image(o, base + 2, 0, 0);
    Image(o, base + 2, 0, h - 0x82);
    Image(o, base + 2, 0, h - 0x10);
    Image(o, base + 2, w - 0x10, 0);
    Image(o, base + 2, w - 0x10, h - 0x82);
    Image(o, base + 2, w - 0x10, h - 0x10);
}

/* 0x0052D940: outside the editor, a selected city object (type 1) shows the
   city name from group 0xC3 (0x15 for editor names). */
void EmpireWindowDrawCityName(const EmpireWindowState *s,
    const EmpireWindowOperations *o)
{
    const int32_t selected = *s->selectedObject;

    if (*s->editorActive == 1 || selected <= 0 || s->objects[selected - 1].type != 1) {
        return;
    }
    o->centered(o->userData, *s->editorNames != 0 ? 0x15 : 0xc3,
        s->cities[*s->selectedCity].nameId, (*s->screenWidth - 0x14c) / 2,
        *s->screenHeight - 0x76, 0x14c, *s->fontTitle, 0, *s->originX, *s->originY);
}

/* 0x0052DA40: the bottom panel shows the selected city's trade, the selected
   route, or the "click a city" hint. Type 3 objects tail-call the native no-op
   0x0051F780, which draws nothing. */
void EmpireWindowDrawInfoPanel(const EmpireWindowState *s,
    const EmpireWindowOperations *o)
{
    const int32_t selected = *s->selectedObject;

    if (selected < 1) {
        if (*s->selectedRoute >= 0) {
            o->routeInfo(o->userData);
            return;
        }
        o->centered(o->userData, 0x2f, 9, *s->originX, *s->screenHeight - 0x4c, 0x280,
            *s->fontNormal, 0, *s->originX, *s->originY);
        return;
    }
    if (s->objects[selected - 1].type == 1) {
        o->cityTrade(o->userData);
    }
}

/* 0x0052E610: in the empire window (id 0x14) the selected route marker names
   its event: active (type 1) in state 5 -> entry 0x10, other active -> 0x11,
   inactive -> 0x0F. An out-of-range event id makes the native read address 2;
   that invalid domain draws nothing here. */
void EmpireWindowDrawRouteInfo(const EmpireWindowState *s,
    const EmpireWindowOperations *o)
{
    int32_t entry, id;
    const ScenarioEvent *event;
    int16_t kind;

    if (*s->windowId != WindowWorldMap) {
        return;
    }
    id = s->markers[*s->selectedRoute].eventId;
    if (id < 0 || id >= *s->eventCount) {
        return;
    }
    event = (const ScenarioEvent *)(const void *)s->events + id;
    kind = event->state;
    entry = event->type != EventRequest ? 0x0f : kind == 5 ? 0x10 : 0x11;
    o->multiline(o->userData, 0x2f, entry, (*s->screenWidth - 0xf0) / 2,
        *s->screenHeight - 0x44, 0xf0, *s->fontNormal, 0, *s->originX, *s->originY);
}
