#include "ui/MapSelectionInvasions.h"

#include <string.h>

enum {
    EventType = 0x02,
    EventLinkCompleted = 0x24,
    EventLinkRefused = 0x26,
    EventFlags = 0x28,
    EventLinkTooLate = 0x52,
    EventLinkDefeat = 0x54,
    EventSubtype = 0x60,
    EventVisited = 0x6e,
    EventRequest = 1,
    EventInvasion = 2,
    EventGiftFromPharaoh = 23
};

static int16_t EventI16(const MapSelectionEventRecord *event,
    size_t offset)
{
    int16_t value;
    memcpy(&value, event->bytes + offset, sizeof(value));
    return value;
}

static uint32_t EventU32(const MapSelectionEventRecord *event,
    size_t offset)
{
    uint32_t value;
    memcpy(&value, event->bytes + offset, sizeof(value));
    return value;
}

static MapSelectionEventRecord *EventById(
    MapSelectionEventList *events, int32_t id)
{
    if (id < 0 || id >= events->count ||
        id >= MapSelectionEventCapacity) return NULL;
    return &events->records[id];
}

static MapSelectionEventRecord *LinkedEvent(
    MapSelectionEventList *events,
    const MapSelectionEventRecord *source, size_t linkOffset)
{
    const int32_t id = EventI16(source, linkOffset);
    MapSelectionEventRecord *const target = EventById(events, id);
    if (target == NULL || (EventU32(target, EventFlags) & 1u) == 0 ||
        EventI16(target, 0) == EventI16(source, 0)) return NULL;
    return target;
}

void MapSelectionMarkLinkedEvents(
    MapSelectionEventList *events,
    MapSelectionEventRecord *event, int32_t depth)
{
    MapSelectionEventRecord *target;
    uint8_t type;
    if (event == NULL || depth >= 7) return;
    ++depth;
    do {
        event->bytes[EventVisited] = 1;
        target = LinkedEvent(events, event, EventLinkCompleted);
        if (target != NULL) {
            MapSelectionMarkLinkedEvents(events, target, depth);
        }
        type = event->bytes[EventType];
        if (type == EventRequest || type == EventGiftFromPharaoh) {
            target = LinkedEvent(events, event, EventLinkRefused);
            if (target != NULL) {
                MapSelectionMarkLinkedEvents(
                    events, target, depth);
            }
            target = LinkedEvent(events, event, EventLinkTooLate);
            if (target != NULL) {
                MapSelectionMarkLinkedEvents(
                    events, target, depth);
            }
        }
        if (type != EventRequest || event->bytes[EventSubtype] == 0 ||
            event->bytes[EventSubtype] > 2) return;
        target = LinkedEvent(events, event, EventLinkDefeat);
        if (target == NULL) return;
        event = target;
        ++depth;
    } while (depth < 8);
}

static MapSelectionEventRecord *NextInvasion(
    MapSelectionEventList *events,
    const MapSelectionEventRecord *previous,
    int32_t *currentEventIndex, uint8_t *invasionSearchFlag)
{
    int32_t index = previous != NULL ? EventI16(previous, 0) + 1 : 0;
    *invasionSearchFlag = 1;
    while (index < events->count &&
           index < MapSelectionEventCapacity) {
        MapSelectionEventRecord *const event = &events->records[index];
        if (event->bytes[EventType] == EventInvasion) {
            const int16_t id = (int16_t)index;
            memcpy(event->bytes, &id, sizeof(id));
            *currentEventIndex = index;
            return event;
        }
        ++index;
    }
    --*currentEventIndex;
    return NULL;
}

int32_t MapSelectionCountInvasions(
    MapSelectionEventList *events, int32_t *currentEventIndex,
    uint8_t *invasionSearchFlag)
{
    MapSelectionEventRecord *event;
    int32_t result = 0;
    int32_t count = events->count;
    if (count < 0) count = 0;
    if (count > MapSelectionEventCapacity) {
        count = MapSelectionEventCapacity;
    }
    for (int32_t index = 0; index < count; ++index) {
        events->records[index].bytes[EventVisited] = 0;
    }
    for (int32_t index = 0; index < count; ++index) {
        if ((EventU32(&events->records[index], EventFlags) & 0x10u) != 0) {
            MapSelectionMarkLinkedEvents(
                events, &events->records[index], 1);
        }
    }
    event = NextInvasion(events, NULL, currentEventIndex,
        invasionSearchFlag);
    while (event != NULL) {
        if (event->bytes[EventVisited] == 0) ++result;
        event = NextInvasion(events, event, currentEventIndex,
            invasionSearchFlag);
    }
    return result;
}
