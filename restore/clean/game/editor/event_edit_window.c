/* Scenario editor: single event window. */
#include "pharaoh/editor/event_edit_window.h"

#include <stddef.h>

enum {
    IS_FESTIVAL = 0x00449690, IS_REQUEST_OR_GIFT = 0x004496B0, HAS_SUBTYPES = 0x00449640,
    USES_ROUTE = 0x00449370, ROUTE_KIND = 0x00449380, HAS_AMOUNT = 0x00449620,
    IS_INVASION = 0x00449630, USES_RESOURCE = 0x004493B0, REQUEST_OR_INVASION = 0x004495D0,
    HAS_PHRASE = 0x00449660, HAS_CHAIN = 0x004495F0, IS_MILITARY = 0x00449600
};

typedef struct Frame {
    const PharaohEventEditContext *c;
    const PharaohEventEditOperations *o;
    const PharaohScenarioEvent *e;
    int32_t x0, y0, font;
} Frame;

static const PharaohNativeGenericButton *button(const Frame *f, int32_t index)
{
    return f->c->buttons + index;
}

static void border(const Frame *f, int32_t style, int32_t index)
{
    f->o->border(f->o->user_data, style, button(f, index), *f->c->focus == index + 1, 0, 0);
}

static void label(const Frame *f, int32_t group, int32_t entry, int32_t dx, int32_t dy)
{
    f->o->draw_catalog(f->o->user_data, group, entry, f->x0 + dx, f->y0 + dy, f->font, 0);
}

static void number(const Frame *f, int32_t value, int32_t index)
{
    border(f, 0, index);
    f->o->button_number(f->o->user_data, value, 0x40, f->c->number_suffix, button(f, index), f->font, 0, 4, 7);
}

/* Fixed value, else the range; a fixed value with a set minimum shows -1. */
static void range_of(int16_t fixed, int16_t min, int16_t max, int16_t *low, int16_t *high)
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

static void year(const Frame *f, int16_t value, int32_t index, int32_t label_dy, int32_t entry)
{
    f->o->draw_catalog_centered(f->o->user_data, 0x2c, entry, f->x0 + 0x28, f->y0 + label_dy, 100, f->font, 0);
    border(f, 0, index);
    f->o->button_number(f->o->user_data, value, 0x2b, f->c->number_suffix, button(f, index), f->font, 0, 4, 7);
    if ((f->e->flags & 1u) == 0) {
        f->o->button_year(f->o->user_data, 1, *f->c->start_year + value, button(f, index), f->font, 0, 4, 0x18);
    } else {
        f->o->button_text(f->o->user_data, 0x2c, 0x96, button(f, index), f->font, 0, 4, 0x18);
    }
}

static void link(const Frame *f, int32_t entry, int32_t dy, int32_t linked, int32_t index,
    int32_t reason_index, uint8_t reason)
{
    const PharaohScenarioEvent *target;
    label(f, 0x2c, entry, 0x8c, dy);
    border(f, 0, index);
    f->o->button_number_left(f->o->user_data, linked, 0x40, f->c->number_suffix, button(f, index),
        f->font, 0, 4, 7);
    if (f->o->link_distinct(f->o->user_data, f->e, linked) == 0) {
        label(f, 0x2c, 0x69, 0x19a, dy);
    } else {
        target = pharaoh_scenario_event_by_id(f->c->events, (size_t)*f->c->event_count, linked);
        label(f, 0x9c, target->type, 0x19a, dy);
    }
    border(f, 0, reason_index);
    f->o->button_text(f->o->user_data, 299, reason + 7, button(f, reason_index), f->font, 0, 4, 7);
}

void pharaoh_event_edit_window_draw(const PharaohEventEditContext *c,
    const PharaohEventEditOperations *o)
{
    const int32_t id = *c->selected;
    PharaohScenarioEvent *e;
    Frame f;
    int16_t low, high;
    int32_t entry;

    if (id < 0 || id >= *c->event_count) {
        o->close(o->user_data);
        return;
    }
    e = &c->events[id];
    if (e->type == 0) {
        o->delete_event(o->user_data, id);
        o->close(o->user_data);
    }
    if (o->is(o->user_data, e, IS_FESTIVAL) != 0 && e->phrase_variant > 4) {
        e->phrase_variant = 0;
    }
    f.c = c;
    f.o = o;
    f.e = e;
    f.x0 = *c->origin_x;
    f.y0 = *c->origin_y;
    f.font = *c->font;
    o->outer_panel(o->user_data, f.x0, f.y0, 0x26, 0x19);
    *c->text_width = 0;
    o->draw_catalog(o->user_data, 0x2c, 0x8b, f.x0 + 0x28, f.y0 + 0x14, *c->title_font, 0);
    o->draw_number(o->user_data, e->id, 0x40, c->number_suffix, *c->text_width + 0x28 + f.x0, f.y0 + 0x14,
        *c->title_font, 0);
    border(&f, 1, 0);
    o->button_text(o->user_data, 0x9c, e->type, button(&f, 0), f.font, 0, 4, 7);
    if (o->is(o->user_data, e, IS_REQUEST_OR_GIFT) != 0) {
        border(&f, 1, 0x14);
        o->button_text(o->user_data, 0x2c, 0xa2 - (e->sender_faction != 0), button(&f, 0x14), f.font, 0, 4, 7);
    }
    border(&f, 1, 0x11);
    entry = (e->flags & 1u) != 0 ? 0x9f : (e->flags & 2u) != 0 ? 0x9e : (e->flags & 0x10u) != 0 ? 0xa0 : 0x9d;
    o->button_text(o->user_data, 0x2c, entry, button(&f, 0x11), f.font, 0, 4, 7);
    if (o->is(o->user_data, e, HAS_SUBTYPES) != 0) {
        border(&f, 1, 0x18);
        o->button_text(o->user_data, o->subtype_group(o->user_data, e), e->subtype, button(&f, 0x18), f.font, 0, 4, 7);
    }
    if ((e->flags & 0x10u) == 0) {
        if ((e->flags & 1u) == 0) {
            border(&f, 0, 1);
            if (e->month < 0x0c) {
                o->button_text(o->user_data, 0x19, e->month, button(&f, 1), f.font, 0, 4, 7);
            }
        }
        range_of(e->year_value, e->year_min, e->year_max, &low, &high);
        year(&f, low, 2, 100, 0x8d);
        year(&f, high, 3, 0xad, 0x8e);
    }
    if (o->is(o->user_data, e, USES_ROUTE) != 0) {
        range_of(e->route_value, e->route_min, e->route_max, &low, &high);
        label(&f, 0x2c, (o->is(o->user_data, e, ROUTE_KIND) != 0) + 0x8f, 0xa0, 0x68);
        number(&f, low, 10);
        label(&f, 0x2c, 0x91, 0x180, 0x68);
        number(&f, high, 11);
    }
    if (o->is(o->user_data, e, HAS_AMOUNT) != 0) {
        range_of(e->amount_value, e->amount_min, e->amount_max, &low, &high);
        label(&f, 0x2c, 0x92 + (e->type == 3), 0x153, 0x94);
        number(&f, low, 7);
        label(&f, 0x2c, 0x91, 0x1e8, 0x94);
        number(&f, high, 8);
    }
    if (o->is(o->user_data, e, IS_INVASION) != 0) {
        range_of(e->invasion.fixed, e->invasion.min, e->invasion.max, &low, &high);
        label(&f, 0x2c, 0x20, 0x153, 0xba);
        number(&f, low, 0x15);
        label(&f, 0x2c, 0x91, 0x1e8, 0xba);
        number(&f, high, 0x16);
    }
    if (o->is(o->user_data, e, USES_RESOURCE) != 0) {
        const int16_t items[3] = {e->item_value, e->item_min, e->item_max};
        int32_t group;
        for (int32_t i = 0; i < 3; ++i) {
            o->border(o->user_data, 0, button(&f, 4 + i), *c->focus - 1 == i + 4, 0, 0);
        }
        if ((int32_t)o->resource_group(o->user_data, e) >= 0) {
            for (int32_t i = 0; i < 3; ++i) {
                if (o->resource_in_range(o->user_data, e, items[i]) != 0) {
                    group = o->resource_group(o->user_data, e);
                    o->button_text(o->user_data, group, items[i], button(&f, 4 + i), f.font, 0, 4, 7);
                }
            }
        }
        if (e->type == 1) {
            label(&f, 0x2c, 0xd5, 0x122, 0xa8);
        }
    }
    if (o->is(o->user_data, e, REQUEST_OR_INVASION) != 0) {
        border(&f, 0, 0x12);
        *c->text_width = 0;
        o->button_number_left(o->user_data, e->months_initial, 0x40, c->number_suffix, button(&f, 0x12),
            f.font, 0, 4, 7);
        o->button_text_left(o->user_data, 0x2c, e->months_initial != 1 ? 0x96 : 0x8c, button(&f, 0x12),
            f.font, 0, *c->text_width + 4, 4);
    }
    if (o->is(o->user_data, e, IS_INVASION) != 0) {
        border(&f, 0, 0x13);
        o->button_text_left(o->user_data, 0x24, e->attack_target, button(&f, 0x13), f.font, 0, 4, 7);
    }
    if (o->is(o->user_data, e, HAS_PHRASE) != 0) {
        label(&f, 0x2c, 0xa3, 0x184, 0xda);
        number(&f, e->phrase_variant, 0x19);
    }
    if (o->is(o->user_data, e, IS_FESTIVAL) != 0) {
        label(&f, 0x2c, 0xd4, 0x184, 0xda);
        border(&f, 0, 0x19);
        o->button_text(o->user_data, 0x9d, e->phrase_variant, button(&f, 0x19), f.font, 0, 4, 7);
    }
    if (o->is(o->user_data, e, HAS_CHAIN) != 0) {
        link(&f, o->is(o->user_data, e, IS_REQUEST_OR_GIFT) != 0 ? 0x97 : 0x9c, 0xf8, e->on_completed, 0x0d,
            0x1a, e->reason[0]);
    }
    if (o->is(o->user_data, e, IS_REQUEST_OR_GIFT) != 0) {
        link(&f, 0x98, 0x118, e->on_refusal, 0x0e, 0x1b, e->reason[1]);
    }
    if (o->is(o->user_data, e, IS_REQUEST_OR_GIFT) != 0) {
        link(&f, e->type == 0x17 ? 0x9a : 0x99, 0x138, e->on_too_late, 0x0f, 0x1c, e->reason[2]);
    }
    if (o->is(o->user_data, e, IS_MILITARY) != 0) {
        link(&f, 0x9b, 0x158, e->on_defeat, 0x10, 0x1d, e->reason[3]);
    }
}
