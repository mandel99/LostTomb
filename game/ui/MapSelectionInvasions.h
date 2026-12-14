#pragma once

#include <stdint.h>

enum { MapSelectionEventCapacity = 150 };

typedef struct MapSelectionEventRecord {
    uint8_t bytes[0x7c];
} MapSelectionEventRecord;

typedef struct MapSelectionEventList {
    int32_t count;
    MapSelectionEventRecord records[MapSelectionEventCapacity];
    uint8_t metadata[24];
} MapSelectionEventList;

_Static_assert(sizeof(MapSelectionEventList) == 18628,
    "native scenario-event list size");

/* Complete typed C translations of native 0x0041E270 and 0x0041E3B0.
   The two former globals modified by the invasion iterator 0x0044BB90 are
   explicit: the event index 0x005D9A40 and the search flag 0x0078A634. */
void MapSelectionMarkLinkedEvents(
    MapSelectionEventList *events,
    MapSelectionEventRecord *event, int32_t depth);
int32_t MapSelectionCountInvasions(
    MapSelectionEventList *events, int32_t *currentEventIndex,
    uint8_t *invasionSearchFlag);
