#include "editor/EventList.h"

#include "runtime/TextLoading.h"

#include <stddef.h>
#include <string.h>
#include "walker/WalkerStateIds.h"
#include "military/FormationIds.h"
#include "military/FormationRecord.h"

enum {
    EventDetailWindow = 0x18,
    EventLimitedCapacity = 120,
    EventTypeTextGroup = 156,
    
    EventFormationCount = 50,
    EventWalkerCount = 2000,
    EventEnemyShipWalker = 92
};

static const char emptyEventTypeName[] = "";

/* Complete typed translation of Pharaoh.exe 0x00448F20. */
const char *EditorEventTypeName(TextSelection *selection,
    int32_t type)
{
    if (type < EventNone || type >= EventTypeCount) return emptyEventTypeName;
    const char *const previous = selection->current;
    TextSelect(selection, EventTypeTextGroup, type);
    const char *const result = selection->current;
    selection->current = previous;
    return result;
}

_Static_assert(offsetof(EditorEventList, selected) == 0x48ac &&
    offsetof(EditorEventList, firstVisible) == 0x48b0,
    "native editor event object layout");
_Static_assert(offsetof(ScenarioEvent, year) == 0x14 &&
    offsetof(ScenarioEvent, isActive) == 0x32 &&
    offsetof(ScenarioEvent, onTooLate) == 0x52 &&
    offsetof(ScenarioEvent, onDefeat) == 0x54 &&
    offsetof(ScenarioEvent, flags) == 0x28 &&
    offsetof(ScenarioEvent, monthsInitial) == 0x2c &&
    offsetof(ScenarioEvent, parentId) == 0x34 &&
    offsetof(ScenarioEvent, phraseVariant) == 0x36 &&
    offsetof(ScenarioEvent, attackTarget) == 0x38 &&
    offsetof(ScenarioEvent, data.invasionData.homeX) == 0x3c &&
    offsetof(ScenarioEvent, data.invasionData.ignoreSoldiers) == 0x4a &&
    offsetof(ScenarioEvent, invasion.max) == 0x5e &&
    offsetof(ScenarioEvent, subtype) == 0x60,
    "event-list native field offsets");

static void ClearValue(ScenarioValue *value)
{
    value->value = -1;
    value->fixed = -1;
    value->min = -1;
    value->max = -1;
}

/* Complete C translation of Pharaoh.exe 0x00448960. */
ScenarioEvent *EditorEventInitialize(
    ScenarioEvent *event)
{
    _Static_assert(offsetof(ScenarioEvent, item) == 0x04 &&
        offsetof(ScenarioEvent, route) == 0x1c &&
        offsetof(ScenarioEvent, invasion) == 0x58,
        "native event value WORDs 0x04..0x22 and 0x58..0x5e");
    ClearValue(&event->item);
    ClearValue(&event->amount);
    ClearValue(&event->year);
    ClearValue(&event->route);
    ClearValue(&event->invasion);
    EditorEventReset(event);
    return event;
}

/* Complete C translation of Pharaoh.exe 0x00448A60. */
void EditorEventResetInvasionData(ScenarioEvent *event)
{
    ScenarioInvasionData *const invasion = &event->data.invasionData;
    invasion->firstFormationId = 0;
    invasion->homeX = 0;
    invasion->homeY = 0;
    invasion->layout = 0;
    invasion->destinationX = 0;
    invasion->destinationY = 0;
    invasion->destinationBuildingId = 0;
    invasion->ignoreSoldiers = 0; /* formationCount is kept */
}

/* Complete C translation of Pharaoh.exe 0x004489C0. */
void EditorEventReset(ScenarioEvent *event)
{
    event->id = -1;
    event->type = 0;
    event->month = 0;
    event->onCompleted = -1;
    event->onRefusal = -1;
    event->onTooLate = -1;
    event->onDefeat = -1;
    event->flags = 2;
    event->year.min = 1;
    event->year.max = 2;
    event->year.fixed = -1;
    event->amount.min = 5;
    event->amount.max = 10;
    event->amount.fixed = -1;
    event->invasion.min = 0;
    event->invasion.max = 49;
    event->invasion.fixed = -1;
    event->item.fixed = 1;
    event->item.min = -1;
    event->item.max = -1;
    event->route.min = 1;
    event->route.max = 8;
    event->route.fixed = -1;
    event->monthsInitial = 2;
    event->monthsLeft = 0;
    event->state = 0;
    event->isActive = 0;
    event->canComplyShown = 0;
    event->parentId = -1;
    event->phraseVariant = 0;
    event->attackTarget = 0;
    EditorEventResetInvasionData(event);
}

/* Complete C translation of Pharaoh.exe 0x0044D680. */
bool EditorEventDue(const EditorEventList *list,
    const ScenarioEvent *event, bool ignoreFlags)
{
    if (!ignoreFlags &&
        (event->flags & (EventFlagChainOnly | EventFlagFired)) != 0u) {
        return false;
    }
    const int32_t eventYear = (int32_t)event->year.value +
        (int32_t)list->scenarioStartYear;
    return list->currentYear == eventYear &&
        list->currentMonth == event->month;
}

/* The native scans formations 1..49 and walkers 1..1999; slot 0 is unused. */
static bool InvasionReferenced(const EditorEventList *list,
    int32_t index)
{
    for (int32_t id = 1; id < EventFormationCount; ++id) {
        const FormationRecord *formation = &list->formations[id];
        if (formation->state == FormationStateInUse && formation->isLegion == 0u &&
            formation->herdKind == 0u &&
            (int32_t)formation->invasionEventId == index) return true;
    }
    for (int32_t id = 1; id < EventWalkerCount; ++id) {
        const WalkerRecord *walker = &list->walkers[id];
        if (walker->state != WalkerStateUnused && walker->type == EventEnemyShipWalker &&
            walker->invasionEventId == index) return true;
    }
    return false;
}

/* Complete C translation of Pharaoh.exe 0x00448D10. */
ScenarioEvent *EditorEventAppend(
    EditorEventList *list, bool limited)
{
    if (limited && list->count > EventLimitedCapacity - 1) return NULL;
    for (int32_t index = 0; index < list->count; ++index) {
        ScenarioEvent *event = &list->events[index];
        if ((event->flags & EventFlagFollowUp) != 0u &&
            (event->flags & EventFlagFired) != 0u &&
            event->isActive == 0u &&
            !EditorEventDue(list, event, true) &&
            (event->type != EventInvasion ||
             !InvasionReferenced(list, index))) {
            return event;
        }
    }
    if (list->count >= EditorEventCapacity) {
        if (!limited) list->capacityWarning(list->userData);
        return NULL;
    }
    ScenarioEvent *event = &list->events[list->count++];
    EditorEventReset(event);
    event->id = (int16_t)(list->count - 1);
    return event;
}

static void DecrementReference(int16_t *reference, int32_t removed)
{
    if (*reference > removed) --*reference;
}

/* Complete C translation of Pharaoh.exe 0x00448E30. */
bool EditorEventErase(EditorEventList *list, int32_t index)
{
    if (index < 0 || index >= list->count) return false;
    if (index < list->count - 1) {
        memmove(&list->events[index], &list->events[index + 1],
            (size_t)(list->count - index - 1) * sizeof(list->events[0]));
        for (int32_t current = index; current < list->count - 1; ++current) {
            list->events[current].id = (int16_t)current;
        }
    }
    --list->count;
    for (int32_t current = 0; current < list->count; ++current) {
        ScenarioEvent *event = &list->events[current];
        DecrementReference(&event->onCompleted, index);
        DecrementReference(&event->onRefusal, index);
        DecrementReference(&event->onTooLate, index);
        DecrementReference(&event->onDefeat, index);
    }
    if (list->firstVisible >= list->count) {
        if (--list->firstVisible < 0) list->firstVisible = 0;
    }
    if (list->selected >= list->count) list->selected = -1;
    return true;
}

/* Opens the detail window of a valid selection unless it is already open;
   the previous window is kept as a DWORD for the back button 0x00448CF0. */
void EditorEventOpenDetail(const EditorEventListWindow *w)
{
    const EditorEventList *list = w->list;
    if (list->selected < 0 || list->selected >= list->count ||
        *w->currentWindow == EventDetailWindow) return;
    const uint8_t previous = *w->currentWindow;
    *w->currentWindow = EventDetailWindow;
    *w->redrawRequested = 1;
    *w->previousWindow = previous;
}

void EditorEventSelectVisible(const EditorEventListWindow *w)
{
    const int32_t selected = *w->buttonParameter + w->list->firstVisible;
    if (selected < 0 || selected >= w->list->count) {
        w->list->selected = -1;
        return;
    }
    w->list->selected = selected;
    EditorEventOpenDetail(w);
}

/* Button parameter 0 scrolls up, 1 down while an event remains below. */
void EditorEventListScroll(const EditorEventListWindow *w)
{
    EditorEventList *list = w->list;
    if (*w->buttonParameter == 0) {
        if (list->firstVisible > 0) --list->firstVisible;
    } else if (*w->buttonParameter == 1) {
        if (list->firstVisible < list->count - 1) ++list->firstVisible;
    }
}

void EditorEventCreate(EditorEventList *list)
{
    ScenarioEvent *event = EditorEventAppend(list, true);
    if (event == NULL) return;
    const int16_t id = event->id;
    EditorEventReset(event);
    event->id = id;
    event->type = 1;
    event->subtype = 0;
    event->flags = 0;
    event->item.fixed = 1;
    event->item.min = -1;
    event->item.max = -1;
    event->year.fixed = 1;
    event->year.min = -1;
    event->year.max = -1;
    event->route.fixed = 1;
    event->route.min = -1;
    event->route.max = -1;
    event->amount.fixed = 8;
    event->amount.min = -1;
    event->amount.max = -1;
    event->monthsInitial = 12;
    event->onCompleted = -1;
    event->onRefusal = -1;
    event->onTooLate = -1;
    event->onDefeat = -1;
}

void EditorEventDeleteSelected(EditorEventList *list)
{
    (void)EditorEventErase(list, list->selected);
}
