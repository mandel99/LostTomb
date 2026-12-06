/* Scenario editor event list summaries. */
#include "pharaoh/editor/event_summary.h"

#include <stdio.h>
#include <string.h>

static void append(char *buffer, size_t size, const char *text)
{
    const size_t used = strlen(buffer);
    snprintf(buffer + used, size - used, "%s", text);
}

static const char *select_text(const PharaohEventSummaryContext *c,
    const PharaohEventSummaryOperations *o, int32_t group, int32_t entry)
{
    o->select_text(o->user_data, group, entry);
    return *c->current_text;
}

static int32_t parent_index(const PharaohEventSummaryContext *c,
    const PharaohEventSummaryOperations *o, const PharaohScenarioEvent *event)
{
    for (int32_t i = 0; i < *c->event_count; ++i) {
        const PharaohScenarioEvent *e = &c->events[i];
        if ((o->has_chain(o->user_data, e) != 0 && e->on_completed == event->id)
                || (o->chains(o->user_data, e) != 0 && e->on_refusal == event->id)
                || (o->chains(o->user_data, e) != 0 && e->on_too_late == event->id)
                || (o->has_followup(o->user_data, e) != 0 && e->on_defeat == event->id)) {
            return i;
        }
    }
    return -1;
}

const char *pharaoh_event_summary_text(const PharaohEventSummaryContext *c,
    const PharaohEventSummaryOperations *o, const PharaohScenarioEvent *e)
{
    const char *saved = *c->current_text, *month, *names[3] = {0};
    char head[256], part[64], amount[64], resources[256], out[1024];
    int16_t values[3] = {-1, -1, -1}, low, high;
    int32_t group;

    month = select_text(c, o, 0x19, e->month);
    (void)select_text(c, o, 0x14, 0);
    (void)select_text(c, o, 0x14, 0);
    group = o->resource_group(o->user_data, e);
    if (group >= 0) {
        values[0] = e->item_value;
        values[1] = e->item_min;
        values[2] = e->item_max;
        for (int32_t i = 0; i < 3; ++i) {
            if (values[i] < o->resource_minimum(o->user_data, e)) {
                *c->current_text = c->empty_text;
            } else {
                o->select_text(o->user_data, group, values[i]);
            }
            names[i] = *c->current_text;
        }
    }
    *c->current_text = saved;
    if ((e->flags & 1u) == 0) {
        if ((e->flags & 0x10u) == 0) {
            snprintf(head, sizeof head, "%s ", month);
        } else {
            snprintf(head, sizeof head, "** ");
        }
    } else {
        const int32_t parent = parent_index(c, o, e);
        if (parent >= 0) {
            snprintf(head, sizeof head, "*%d ", parent);
        } else {
            snprintf(head, sizeof head, "*** ");
        }
    }
    if (e->year_value < 0) {
        low = e->year_min;
        high = e->year_max;
    } else if (e->year_min >= 0) {
        low = high = -1;
    } else {
        low = high = e->year_value;
    }
    snprintf(part, sizeof part, "+%d", low);
    append(head, sizeof head, part);
    if (low < high) {
        snprintf(part, sizeof part, "-%d", high);
        append(head, sizeof head, part);
    }
    amount[0] = 0;
    if (o->has_amount(o->user_data, e) != 0) {
        if (e->amount_value < 0) {
            low = e->amount_min;
            high = e->amount_max;
        } else if (e->amount_min < 0) {
            low = high = e->amount_value;
        } else {
            low = high = -1;
        }
        if (low < high) {
            snprintf(amount, sizeof amount, " %d-%d", low, high);
        } else {
            snprintf(amount, sizeof amount, " %d", low);
        }
    }
    resources[0] = ' ';
    resources[1] = 0;
    for (int32_t i = 0; i < 3; ++i) {
        if (values[i] > 0) {
            if (resources[1] != 0) {
                append(resources, sizeof resources, "/");
            }
            append(resources, sizeof resources, names[i]);
        }
    }
    if (o->resource_enabled(o->user_data, e) == 0) {
        snprintf(out, sizeof out, "%s%s", head, amount);
    } else {
        snprintf(out, sizeof out, "%s%s%s", head, amount, resources);
    }
    {
        const size_t n = strlen(out);
        memcpy(c->summary, out, (n < 40 ? n : 40) + 1);
        c->summary[40] = 0;
    }
    return c->summary;
}
