/* Scenario editor event list summaries. */
#include "editor/EventSummary.h"

#include <stdio.h>
#include <string.h>

static void Append(char *buffer, size_t size, const char *text)
{
    const size_t used = strlen(buffer);
    snprintf(buffer + used, size - used, "%s", text);
}

static const char *SelectText(const EventSummaryContext *c,
    const EventSummaryOperations *o, int32_t group, int32_t entry)
{
    o->selectText(o->userData, group, entry);
    return *c->currentText;
}

static int32_t ParentIndex(const EventSummaryContext *c,
    const EventSummaryOperations *o, const ScenarioEvent *event)
{
    for (int32_t i = 0; i < *c->eventCount; ++i) {
        const ScenarioEvent *e = &c->events[i];
        if ((o->hasChain(o->userData, e) != 0 && e->onCompleted == event->id)
                || (o->chains(o->userData, e) != 0 && e->onRefusal == event->id)
                || (o->chains(o->userData, e) != 0 && e->onTooLate == event->id)
                || (o->hasFollowup(o->userData, e) != 0 && e->onDefeat == event->id)) {
            return i;
        }
    }
    return -1;
}

const char *EventSummaryText(const EventSummaryContext *c,
    const EventSummaryOperations *o, const ScenarioEvent *e)
{
    const char *saved = *c->currentText, *month, *names[3] = {0};
    char head[256], part[64], amount[64], resources[256], out[1024];
    int16_t values[3] = {-1, -1, -1}, low, high;
    int32_t group;

    month = SelectText(c, o, 0x19, e->month);
    (void)SelectText(c, o, 0x14, 0);
    (void)SelectText(c, o, 0x14, 0);
    group = o->resourceGroup(o->userData, e);
    if (group >= 0) {
        values[0] = e->itemValue;
        values[1] = e->itemMin;
        values[2] = e->itemMax;
        for (int32_t i = 0; i < 3; ++i) {
            if (values[i] < o->resourceMinimum(o->userData, e)) {
                *c->currentText = c->emptyText;
            } else {
                o->selectText(o->userData, group, values[i]);
            }
            names[i] = *c->currentText;
        }
    }
    *c->currentText = saved;
    if ((e->flags & EventFlagChainOnly) == 0) {
        if ((e->flags & EventFlagByFavour) == 0) {
            snprintf(head, sizeof head, "%s ", month);
        } else {
            snprintf(head, sizeof head, "** ");
        }
    } else {
        const int32_t parent = ParentIndex(c, o, e);
        if (parent >= 0) {
            snprintf(head, sizeof head, "*%d ", parent);
        } else {
            snprintf(head, sizeof head, "*** ");
        }
    }
    if (e->yearValue < 0) {
        low = e->yearMin;
        high = e->yearMax;
    } else if (e->yearMin >= 0) {
        low = high = -1;
    } else {
        low = high = e->yearValue;
    }
    snprintf(part, sizeof part, "+%d", low);
    Append(head, sizeof head, part);
    if (low < high) {
        snprintf(part, sizeof part, "-%d", high);
        Append(head, sizeof head, part);
    }
    amount[0] = 0;
    if (o->hasAmount(o->userData, e) != 0) {
        if (e->amountValue < 0) {
            low = e->amountMin;
            high = e->amountMax;
        } else if (e->amountMin < 0) {
            low = high = e->amountValue;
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
                Append(resources, sizeof resources, "/");
            }
            Append(resources, sizeof resources, names[i]);
        }
    }
    if (o->resourceEnabled(o->userData, e) == 0) {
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
