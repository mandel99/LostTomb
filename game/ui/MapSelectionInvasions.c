#include "ui/MapSelectionInvasions.h"

#include <stddef.h>

static ScenarioEvent *EventById(
    ScenarioEventManager *events, int32_t id)
{
    if (id < 0 || id >= events->count ||
        id >= ScenarioEventCapacity) return NULL;
    return &events->events[id];
}

static ScenarioEvent *LinkedEvent(
    ScenarioEventManager *events,
    const ScenarioEvent *source, int16_t linkedId)
{
    ScenarioEvent *const target = EventById(events, linkedId);
    if (target == NULL || (target->flags & EventFlagChainOnly) == 0 ||
        target->id == source->id) return NULL;
    return target;
}

void MapSelectionMarkLinkedEvents(
    ScenarioEventManager *events,
    ScenarioEvent *event, int32_t depth)
{
    ScenarioEvent *target;
    uint8_t type;
    if (event == NULL || depth >= 7) return;
    ++depth;
    do {
        event->chainMarked = 1;
        target = LinkedEvent(events, event, event->onCompleted);
        if (target != NULL) {
            MapSelectionMarkLinkedEvents(events, target, depth);
        }
        type = event->type;
        if (type == EventRequest || type == EventGiftFromPharaoh) {
            target = LinkedEvent(events, event, event->onRefusal);
            if (target != NULL) {
                MapSelectionMarkLinkedEvents(
                    events, target, depth);
            }
            target = LinkedEvent(events, event, event->onTooLate);
            if (target != NULL) {
                MapSelectionMarkLinkedEvents(
                    events, target, depth);
            }
        }
        if (type != EventRequest || event->subtype == 0 ||
            event->subtype > 2) return;
        target = LinkedEvent(events, event, event->onDefeat);
        if (target == NULL) return;
        event = target;
        ++depth;
    } while (depth < 8);
}

static ScenarioEvent *NextInvasion(
    ScenarioEventManager *events,
    const ScenarioEvent *previous,
    int32_t *currentEventIndex, uint8_t *invasionSearchFlag)
{
    int32_t index = previous != NULL ? previous->id + 1 : 0;
    *invasionSearchFlag = 1;
    while (index < events->count &&
           index < ScenarioEventCapacity) {
        ScenarioEvent *const event = &events->events[index];
        if (event->type == EventInvasion) {
            event->id = (int16_t)index;
            *currentEventIndex = index;
            return event;
        }
        ++index;
    }
    --*currentEventIndex;
    return NULL;
}

int32_t MapSelectionCountInvasions(
    ScenarioEventManager *events, int32_t *currentEventIndex,
    uint8_t *invasionSearchFlag)
{
    ScenarioEvent *event;
    int32_t result = 0;
    int32_t count = events->count;
    if (count < 0) count = 0;
    if (count > ScenarioEventCapacity) {
        count = ScenarioEventCapacity;
    }
    for (int32_t index = 0; index < count; ++index) {
        events->events[index].chainMarked = 0;
    }
    for (int32_t index = 0; index < count; ++index) {
        if ((events->events[index].flags & EventFlagByFavour) != 0) {
            MapSelectionMarkLinkedEvents(
                events, &events->events[index], 1);
        }
    }
    event = NextInvasion(events, NULL, currentEventIndex,
        invasionSearchFlag);
    while (event != NULL) {
        if (event->chainMarked == 0) ++result;
        event = NextInvasion(events, event, currentEventIndex,
            invasionSearchFlag);
    }
    return result;
}
