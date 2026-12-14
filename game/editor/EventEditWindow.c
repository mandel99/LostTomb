/* Scenario editor: single event window. */
#include "editor/EventEditWindow.h"

#include <stddef.h>
#include "events/EventQueries.h"

typedef struct Frame {
    const EventEditContext *c;
    const EventEditOperations *o;
    const ScenarioEvent *e;
    int32_t x0, y0, font;
} Frame;

static const NativeGenericButton *Button(const Frame *f, int32_t index)
{
    return f->c->buttons + index;
}

static void Border(const Frame *f, int32_t style, int32_t index)
{
    f->o->border(f->o->userData, style, Button(f, index), *f->c->focus == index + 1, 0, 0);
}

static void Label(const Frame *f, int32_t group, int32_t entry, int32_t dx, int32_t dy)
{
    f->o->drawCatalog(f->o->userData, group, entry, f->x0 + dx, f->y0 + dy, f->font, 0);
}

static void Number(const Frame *f, int32_t value, int32_t index)
{
    Border(f, 0, index);
    f->o->buttonNumber(f->o->userData, value, 0x40, f->c->numberSuffix, Button(f, index), f->font, 0, 4, 7);
}

/* Fixed value, else the range; a fixed value with a set minimum shows -1. */
static void RangeOf(int16_t fixed, int16_t min, int16_t max, int16_t *low, int16_t *high)
{
    if (fixed < 0) {
        *low = min;
        *high = max;
    } else if (min >= 0) {
        *low = *high = -1;
    } else {
        *low = *high = fixed;
    }
}

static void Year(const Frame *f, int16_t value, int32_t index, int32_t labelDy, int32_t entry)
{
    f->o->drawCatalogCentered(f->o->userData, 0x2c, entry, f->x0 + 0x28, f->y0 + labelDy, 100, f->font, 0);
    Border(f, 0, index);
    f->o->buttonNumber(f->o->userData, value, 0x2b, f->c->numberSuffix, Button(f, index), f->font, 0, 4, 7);
    if ((f->e->flags & EventFlagChainOnly) == 0) {
        f->o->buttonYear(f->o->userData, 1, *f->c->startYear + value, Button(f, index), f->font, 0, 4, 0x18);
    } else {
        f->o->buttonText(f->o->userData, 0x2c, 0x96, Button(f, index), f->font, 0, 4, 0x18);
    }
}

static void Link(const Frame *f, int32_t entry, int32_t dy, int32_t linked, int32_t index,
    int32_t reasonIndex, uint8_t reason)
{
    const ScenarioEvent *target;
    Label(f, 0x2c, entry, 0x8c, dy);
    Border(f, 0, index);
    f->o->buttonNumberLeft(f->o->userData, linked, 0x40, f->c->numberSuffix, Button(f, index),
        f->font, 0, 4, 7);
    if (f->o->linkDistinct(f->o->userData, f->e, linked) == 0) {
        Label(f, 0x2c, 0x69, 0x19a, dy);
    } else {
        target = ScenarioEventById(f->c->events, (size_t)*f->c->eventCount, linked);
        Label(f, 0x9c, target->type, 0x19a, dy);
    }
    Border(f, 0, reasonIndex);
    f->o->buttonText(f->o->userData, 299, reason + 7, Button(f, reasonIndex), f->font, 0, 4, 7);
}

void EventEditWindowDraw(const EventEditContext *c,
    const EventEditOperations *o)
{
    const int32_t id = *c->selected;
    ScenarioEvent *e;
    Frame f;
    int16_t low, high;
    int32_t entry;

    if (id < 0 || id >= *c->eventCount) {
        o->close(o->userData);
        return;
    }
    e = &c->events[id];
    if (e->type == EventNone) {
        o->deleteEvent(o->userData, id);
        o->close(o->userData);
    }
    if (o->isFestival(o->userData, e) != 0 && e->phraseVariant > 4) {
        e->phraseVariant = 0;
    }
    f.c = c;
    f.o = o;
    f.e = e;
    f.x0 = *c->originX;
    f.y0 = *c->originY;
    f.font = *c->font;
    o->outerPanel(o->userData, f.x0, f.y0, 0x26, 0x19);
    *c->textWidth = 0;
    o->drawCatalog(o->userData, 0x2c, 0x8b, f.x0 + 0x28, f.y0 + 0x14, *c->titleFont, 0);
    o->drawNumber(o->userData, e->id, 0x40, c->numberSuffix, *c->textWidth + 0x28 + f.x0, f.y0 + 0x14,
        *c->titleFont, 0);
    Border(&f, 1, 0);
    o->buttonText(o->userData, 0x9c, e->type, Button(&f, 0), f.font, 0, 4, 7);
    if (o->isRequestOrGift(o->userData, e) != 0) {
        Border(&f, 1, 0x14);
        o->buttonText(o->userData, 0x2c, 0xa2 - (e->senderFaction != 0), Button(&f, 0x14), f.font, 0, 4, 7);
    }
    Border(&f, 1, 0x11);
    entry = (e->flags & EventFlagChainOnly) != 0 ? 0x9f : (e->flags & EventFlagRecurring) != 0 ? 0x9e : (e->flags & EventFlagByFavour) != 0 ? 0xa0 : 0x9d;
    o->buttonText(o->userData, 0x2c, entry, Button(&f, 0x11), f.font, 0, 4, 7);
    if (o->hasSubtypes(o->userData, e) != 0) {
        Border(&f, 1, 0x18);
        o->buttonText(o->userData, o->subtypeGroup(o->userData, e), e->subtype, Button(&f, 0x18), f.font, 0, 4, 7);
    }
    if ((e->flags & EventFlagByFavour) == 0) {
        if ((e->flags & EventFlagChainOnly) == 0) {
            Border(&f, 0, 1);
            if (e->month < 0x0c) {
                o->buttonText(o->userData, 0x19, e->month, Button(&f, 1), f.font, 0, 4, 7);
            }
        }
        RangeOf(e->yearValue, e->yearMin, e->yearMax, &low, &high);
        Year(&f, low, 2, 100, 0x8d);
        Year(&f, high, 3, 0xad, 0x8e);
    }
    if (o->usesRoute(o->userData, e) != 0) {
        RangeOf(e->routeValue, e->routeMin, e->routeMax, &low, &high);
        Label(&f, 0x2c, (o->hasRouteKind(o->userData, e) != 0) + 0x8f, 0xa0, 0x68);
        Number(&f, low, 10);
        Label(&f, 0x2c, 0x91, 0x180, 0x68);
        Number(&f, high, 11);
    }
    if (o->hasAmount(o->userData, e) != 0) {
        RangeOf(e->amountValue, e->amountMin, e->amountMax, &low, &high);
        Label(&f, 0x2c, 0x92 + (e->type == EventEarthquake), 0x153, 0x94);
        Number(&f, low, 7);
        Label(&f, 0x2c, 0x91, 0x1e8, 0x94);
        Number(&f, high, 8);
    }
    if (o->isInvasion(o->userData, e) != 0) {
        RangeOf(e->invasion.fixed, e->invasion.min, e->invasion.max, &low, &high);
        Label(&f, 0x2c, 0x20, 0x153, 0xba);
        Number(&f, low, 0x15);
        Label(&f, 0x2c, 0x91, 0x1e8, 0xba);
        Number(&f, high, 0x16);
    }
    if (o->usesResource(o->userData, e) != 0) {
        const int16_t items[3] = {e->itemValue, e->itemMin, e->itemMax};
        int32_t group;
        for (int32_t i = 0; i < 3; ++i) {
            o->border(o->userData, 0, Button(&f, 4 + i), *c->focus - 1 == i + 4, 0, 0);
        }
        if ((int32_t)o->resourceGroup(o->userData, e) >= 0) {
            for (int32_t i = 0; i < 3; ++i) {
                if (o->resourceInRange(o->userData, e, items[i]) != 0) {
                    group = o->resourceGroup(o->userData, e);
                    o->buttonText(o->userData, group, items[i], Button(&f, 4 + i), f.font, 0, 4, 7);
                }
            }
        }
        if (e->type == EventRequest) {
            Label(&f, 0x2c, 0xd5, 0x122, 0xa8);
        }
    }
    if (o->isRequestOrInvasion(o->userData, e) != 0) {
        Border(&f, 0, 0x12);
        *c->textWidth = 0;
        o->buttonNumberLeft(o->userData, e->monthsInitial, 0x40, c->numberSuffix, Button(&f, 0x12),
            f.font, 0, 4, 7);
        o->buttonTextLeft(o->userData, 0x2c, e->monthsInitial != 1 ? 0x96 : 0x8c, Button(&f, 0x12),
            f.font, 0, *c->textWidth + 4, 4);
    }
    if (o->isInvasion(o->userData, e) != 0) {
        Border(&f, 0, 0x13);
        o->buttonTextLeft(o->userData, 0x24, e->attackTarget, Button(&f, 0x13), f.font, 0, 4, 7);
    }
    if (o->hasPhrase(o->userData, e) != 0) {
        Label(&f, 0x2c, 0xa3, 0x184, 0xda);
        Number(&f, e->phraseVariant, 0x19);
    }
    if (o->isFestival(o->userData, e) != 0) {
        Label(&f, 0x2c, 0xd4, 0x184, 0xda);
        Border(&f, 0, 0x19);
        o->buttonText(o->userData, 0x9d, e->phraseVariant, Button(&f, 0x19), f.font, 0, 4, 7);
    }
    if (o->hasChain(o->userData, e) != 0) {
        Link(&f, o->isRequestOrGift(o->userData, e) != 0 ? 0x97 : 0x9c, 0xf8, e->onCompleted, 0x0d,
            0x1a, e->reason[0]);
    }
    if (o->isRequestOrGift(o->userData, e) != 0) {
        Link(&f, 0x98, 0x118, e->onRefusal, 0x0e, 0x1b, e->reason[1]);
    }
    if (o->isRequestOrGift(o->userData, e) != 0) {
        Link(&f, e->type == EventGiftFromPharaoh ? 0x9a : 0x99, 0x138, e->onTooLate, 0x0f, 0x1c, e->reason[2]);
    }
    if (o->isMilitary(o->userData, e) != 0) {
        Link(&f, 0x9b, 0x158, e->onDefeat, 0x10, 0x1d, e->reason[3]);
    }
}
