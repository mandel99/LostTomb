/* Follow-up events scheduled by a parent event. */
#include "events/EventFollowup.h"

#include <string.h>
#include "events/EventQueries.h"

static void FixedRange(const ScenarioValue *value, int16_t fixed, int16_t min,
    int16_t max, int16_t *low, int16_t *high)
{
    if (fixed < 0) {
        *low = min;
        *high = max;
    } else if (ScenarioValueChoiceCount(value) == 1) {
        *low = fixed;
        *high = fixed;
    } else {
        *low = -1;
        *high = -1;
    }
}

void EventScheduleFollowup(const EventFollowupContext *c,
    const EventFollowupOperations *o, const ScenarioEvent *parent,
    int32_t templateId, int16_t reason)
{
    const ScenarioEvent *templateEvent =
        ScenarioEventById(c->events, (size_t)*c->eventCount, templateId);
    ScenarioEvent *e;
    int16_t id, low, high, delay, years;
    int32_t month;

    if (templateEvent == NULL) {
        return;
    }
    e = o->append(o->userData, 0);
    if (e == NULL) {
        return;
    }
    id = e->id;
    memcpy(e, templateEvent, sizeof(*e));
    e->id = id;
    o->reset(o->userData, e);
    e->flags = EventFlagFollowUp;
    if (EventUsesTradeCity(e) == EventUsesTradeCity(parent)) {
        FixedRange(&e->route, e->routeValue, e->routeMin, e->routeMax, &low, &high);
        if (low <= parent->routeRuntimeValue && parent->routeRuntimeValue <= high) {
            e->routeRuntimeValue = parent->routeRuntimeValue;
        }
    }
    if (EventTypeUsesResource(e) && EventTypeUsesResource(parent)
            && o->resourceInRange(o->userData, e, parent->itemRuntimeValue) != 0) {
        FixedRange(&e->item, e->itemValue, e->itemMin, e->itemMax, &low, &high);
        if (low <= parent->itemRuntimeValue && parent->itemRuntimeValue <= high) {
            e->itemRuntimeValue = parent->itemRuntimeValue;
        }
    }
    e->parentPhrase = reason;
    e->parentId = parent->id;
    e->parentCity = EventUsesTradeCity(parent) ? (uint8_t)parent->routeRuntimeValue : 0;
    e->parentAmount = parent->amountRuntimeValue;
    e->parentItem = parent->itemRuntimeValue;
    e->parentPhraseVariant = parent->phraseVariant;
    delay = e->yearRuntimeValue;
    month = (*c->month + delay) % 12;
    years = (int16_t)(delay / 12);
    e->month = (uint8_t)month;
    if ((month & 0xff) < *c->month) {
        ++years;
    }
    e->yearRuntimeValue = (int16_t)(*c->year - *c->startYear + years);
    if (delay == 0 && o->deferredAllows(o->userData, e->id) == 0) {
        if (e->type == EventInvasion) {
            o->processInvasion(o->userData, e);
        } else {
            o->process(o->userData, e);
        }
    }
}
