#include "editor/EventButtons.h"

enum {
    FlagChainOnly = 1,
    FlagRecurring = 2,
    FlagByFavour = 0x10,
    FestivalGods = 5,
    EventReasons = 7,
    AttackTargets = 5,
    MonthsPerYear = 12,
    ItemSlots = 3,
    TypeStep = 75,
    TypeYOffset = 50,
    TypeRows = 15,
    SubtypeX = 417,
    SubtypeY = 138,
    ReasonX = 150,
    ReasonY = 200,
    ItemStep = 50,
    ItemTwoColumns = 16,
    RowsAuto = -1,
    DialogX = 200,
    DialogY = 40,
    GroupMonthsShort = 25,
    GroupEventTypes = 156,
    GroupGodNames = 157,
    GroupEventReasons = 299,
    LinkNoneTyped = 999,
    LinkCompleted = 0,
    LinkRefused = 1,
    LinkTooLate = 2,
    LinkDefeat = 3
};

static bool HasLink(const EventEditorContext *c,
    const ScenarioEvent *e, int32_t link);

static bool SelectableType(int32_t type, uint8_t mummyAllowed)
{
    if (type == EventNone || type == EventEarthquake ||
        type == EventRevolt || type == EventChangePharaoh)
        return false;
    return type != EventMummy || mummyAllowed != 0u;
}

static void OpenList(EventEditorContext *c, int32_t x, int32_t y,
    int32_t count, int32_t group, bool keep,
    enum EditorChoiceHandler handler, int32_t rows)
{
    c->openList(c->userData, x, y, count, group, keep, handler, rows,
        &c->editorValue);
}

void EditorEventTypeChosen(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    int16_t type = c->editorValue;
    if (e != NULL && type >= 0 && type < EventTypeCount &&
        e->type != (uint8_t)type) c->setType(c->userData, e, type);
}

void EditorEventPhraseChosen(EventEditorContext *c)
{
    if (c->selectedEvent != NULL && c->editorPhrase < FestivalGods)
        c->selectedEvent->phraseVariant = c->editorPhrase;
}

void EditorEventTypeButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    int32_t type, count = 0;
    if (e == NULL) return;
    c->editorValue = e->type;
    for (type = 0; type < EventTypeCount; ++type)
        if (SelectableType(type, c->mummyAllowed)) c->selectItems[count++] = type;
    OpenList(c, c->displayMode * TypeStep + TypeStep,
        c->displayMode * TypeStep - TypeYOffset, count, GroupEventTypes,
        true, EditorChooseType, TypeRows);
    c->redrawRequested = true;
}

/* After the range check the native moves a valid (non-negative) item into
   an earlier invalid slot: the first slot takes the second or else the third,
   then the second takes the third. */
static void CompactItems(int16_t items[ItemSlots])
{
    if (items[0] < 0 && items[1] >= 0) { items[0] = items[1]; items[1] = -1; }
    else if (items[0] < 0 && items[2] >= 0) { items[0] = items[2]; items[2] = -1; }
    if (items[1] < 0 && items[2] >= 0) { items[1] = items[2]; items[2] = -1; }
}

static int32_t FirstResource(const EventEditorContext *c,
    const ScenarioEvent *e)
{
    int32_t resource;
    for (resource = c->resourceMin(c->userData, e);
         resource < c->resourceMax(c->userData, e); ++resource)
        if (c->resourceInRange(c->userData, e, resource)) return resource;
    return 0;
}

void EditorEventSubtypeChosen(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    int16_t subtype = c->editorValue;
    int16_t items[ItemSlots];
    int32_t first, i;
    if (e == NULL || subtype < 0 || subtype >= c->subtypeCount(c->userData, e) ||
        e->subtype == (uint8_t)subtype) return;
    e->subtype = (uint8_t)subtype;
    if (!c->showsResource(c->userData, e)) return;
    first = FirstResource(c, e);
    items[0] = e->itemValue; items[1] = e->itemMin; items[2] = e->itemMax;
    for (i = 0; i < ItemSlots; ++i)
        if (!c->resourceInRange(c->userData, e, items[i]))
            items[i] = (int16_t)(i == 0 ? first : -1);
    CompactItems(items);
    e->itemValue = items[0]; e->itemMin = items[1]; e->itemMax = items[2];
}

void EditorEventSubtypeButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    if (e == NULL || !c->hasSubtype(c->userData, e)) return;
    c->editorValue = e->subtype;
    OpenList(c, SubtypeX, SubtypeY, c->subtypeCount(c->userData, e),
        c->subtypeGroup(c->userData, e), false,
        EditorChooseSubtype, RowsAuto);
    c->redrawRequested = true;
}

void EditorEventMonthChosen(EventEditorContext *c)
{
    if (c->selectedEvent != NULL) c->selectedEvent->month = (uint8_t)c->editorValue;
}

void EditorEventMonthButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    if (e == NULL || (e->flags & FlagByFavour) != 0u) return;
    OpenList(c, DialogX, DialogY, MonthsPerYear, GroupMonthsShort,
        false, EditorChooseMonth, RowsAuto);
    c->redrawRequested = true;
}

static void OpenNumber(EventEditorContext *c,
    enum EditorNumericHandler handler)
{
    c->openNumericInput(c->userData, DialogX, DialogY,
        &c->editorValue, handler);
}

static void RangeButton(EventEditorContext *c, bool isYear,
    enum EditorNumericHandler handler)
{
    ScenarioEvent *e = c->selectedEvent;
    if (e == NULL || (isYear && (e->flags & FlagByFavour) != 0u)) {
        return;
    }
    c->editorField = (int16_t)c->buttonParameter;
    OpenNumber(c, handler);
    c->redrawRequested = true;
}

void EditorEventYearButton(EventEditorContext *c)
{
    RangeButton(c, true, EditorNumberYear);
}

void EditorEventAmountButton(EventEditorContext *c)
{
    RangeButton(c, false, EditorNumberAmount);
}

void EditorEventInvaderButton(EventEditorContext *c)
{
    RangeButton(c, false, EditorNumberInvader);
}

void EditorEventRouteButton(EventEditorContext *c)
{
    RangeButton(c, false, EditorNumberRoute);
}

void EditorEventLinkButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    const int32_t link = c->buttonParameter;
    if (e == NULL || link < LinkCompleted || link > LinkDefeat ||
        !HasLink(c, e, link)) {
        return;
    }
    c->editorField = (int16_t)link;
    c->editorValue = LinkNoneTyped;
    OpenNumber(c, EditorNumberLink);
    c->redrawRequested = true;
}

void EditorEventTriggerButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    if (e == NULL) return;
    if (e->flags == 0u) e->flags = FlagRecurring;
    else if ((e->flags & FlagRecurring) != 0u) e->flags = FlagChainOnly;
    else if ((e->flags & FlagChainOnly) != 0u)
        e->flags = e->type == EventInvasion ? FlagByFavour : 0u;
    else e->flags = 0u;
    c->redrawRequested = true;
}

void EditorEventSenderButton(EventEditorContext *c)
{
    if (c->selectedEvent == NULL) return;
    c->selectedEvent->senderFaction = c->selectedEvent->senderFaction == 0u;
    c->redrawRequested = true;
}

void EditorEventMonthsButton(EventEditorContext *c)
{
    if (c->selectedEvent == NULL ||
        !EventHasMonths(c->selectedEvent)) {
        return;
    }
    OpenNumber(c, EditorNumberMonths);
}

void EditorEventPhraseButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    if (e == NULL) {
        return;
    }
    if (EditorEventHasPhraseNumber(e)) {
        OpenNumber(c, EditorNumberPhrase);
        return;
    }
    if (EditorEventHasPhraseList(e)) {
        c->openPhraseList(c->userData, DialogX, DialogY,
            FestivalGods, GroupGodNames, &c->editorPhrase,
            EditorChoosePhrase);
    }
}

void EditorEventAttackTargetButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    if (e == NULL || e->type != EventInvasion) return;
    if (++e->attackTarget >= AttackTargets) e->attackTarget = 0;
    c->redrawRequested = true;
}

/* The reason buttons query the link even without a selected event; the
   native passes the NULL event on to the query. */
static bool HasLink(const EventEditorContext *c,
    const ScenarioEvent *e, int32_t link)
{
    if (link == LinkCompleted) return c->hasChain(c->userData, e) != 0;
    if (link == LinkDefeat) return c->hasFollowup(c->userData, e) != 0;
    return c->typeChains(c->userData, e) != 0;
}

static void ReasonChosen(EventEditorContext *c, int32_t link)
{
    if (c->selectedEvent != NULL)
        c->selectedEvent->reason[link] = (uint8_t)c->editorValue;
}

void EditorEventReasonCompletedChosen(EventEditorContext *c)
{ ReasonChosen(c, LinkCompleted); }
void EditorEventReasonRefusedChosen(EventEditorContext *c)
{ ReasonChosen(c, LinkRefused); }
void EditorEventReasonTooLateChosen(EventEditorContext *c)
{ ReasonChosen(c, LinkTooLate); }
void EditorEventReasonDefeatChosen(EventEditorContext *c)
{ ReasonChosen(c, LinkDefeat); }

static void ReasonButton(EventEditorContext *c, int32_t link,
    enum EditorChoiceHandler handler)
{
    if (!HasLink(c, c->selectedEvent, link)) return;
    OpenList(c, ReasonX, ReasonY, EventReasons, GroupEventReasons,
        false, handler, RowsAuto);
}

void EditorEventReasonCompletedButton(EventEditorContext *c)
{ ReasonButton(c, LinkCompleted, EditorChooseReasonCompleted); }
void EditorEventReasonRefusedButton(EventEditorContext *c)
{ ReasonButton(c, LinkRefused, EditorChooseReasonRefused); }
void EditorEventReasonTooLateButton(EventEditorContext *c)
{ ReasonButton(c, LinkTooLate, EditorChooseReasonTooLate); }
void EditorEventReasonDefeatButton(EventEditorContext *c)
{ ReasonButton(c, LinkDefeat, EditorChooseReasonDefeat); }

void EditorEventItemChosen(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    int16_t items[ItemSlots], field;
    if (e == NULL) return;
    if (c->resourceMin(c->userData, e) > 0 &&
        c->editorValue < c->resourceMin(c->userData, e)) c->editorValue = -1;
    field = c->editorField;
    if (field < 0 || field >= ItemSlots) return;
    items[0] = e->itemValue; items[1] = e->itemMin; items[2] = e->itemMax;
    items[field] = c->editorValue;
    CompactItems(items);
    e->itemValue = items[0]; e->itemMin = items[1]; e->itemMax = items[2];
}

void EditorEventItemButton(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    int32_t count, rows, parameter;
    if (e == NULL) return;
    count = c->resourceList(c->userData, e, c->selectItems);
    rows = count >= ItemTwoColumns ? (count + 1) / 2 : count;
    parameter = c->buttonParameter;
    c->editorField = (int16_t)parameter;
    if (count > 1) {
        int32_t at = c->displayMode * ItemStep;
        OpenList(c, at, at, count, c->resourceGroup(c->userData, e), true,
            EditorChooseItem, rows);
    } else if (count == 1) {
        c->editorValue = (int16_t)(parameter == 0 ? c->selectItems[0] : 0);
        EditorEventItemChosen(c);
    }
}

static void RangePack(ScenarioValue *range, int16_t first,
    int16_t second, int16_t third)
{
    if (first < 0) {
        if (second >= 0) {
            first = second;
            second = -1;
        } else if (third >= 0) {
            first = third;
            third = -1;
        }
    }
    if (second < 0 && third >= 0) {
        second = third;
        third = -1;
    }
    range->fixed = first;
    range->min = second;
    range->max = third;
}

static void RangeStore(ScenarioValue *range, int16_t fixed,
    int16_t minimum, int16_t maximum)
{
    range->fixed = fixed;
    range->min = minimum;
    range->max = maximum;
}

static void EditRange(EventEditorContext *c,
    ScenarioValue *range)
{
    int16_t low;
    int16_t high;
    const int16_t value = c->editorValue;
    if (range->fixed < 0) {
        low = range->min;
        high = range->max;
    } else if (range->min < 0) {
        low = range->fixed;
        high = range->fixed;
    } else {
        low = -1;
        high = -1;
    }
    if (c->editorField == 1) {
        if (low > value) low = value;
        if (low < 0 || low == value) {
            RangeStore(range, value, -1, -1);
        } else if (value < 0) {
            RangePack(range, low, -1, -1);
        } else if (low > value) {
            RangeStore(range, -1, value, low);
        } else {
            RangeStore(range, -1, low, value);
        }
    } else if (c->editorField == 0) {
        if (high < value) high = value;
        if (value < 0 || high == value) {
            RangeStore(range, high, -1, -1);
        } else if (high < 0) {
            RangeStore(range, value, -1, -1);
        } else if (value > high) {
            RangeStore(range, -1, high, value);
        } else {
            RangeStore(range, -1, value, high);
        }
    }
}

void EditorEventYearCompleted(EventEditorContext *c)
{
    if (c->selectedEvent != NULL) EditRange(c, &c->selectedEvent->year);
}

void EditorEventAmountCompleted(EventEditorContext *c)
{
    if (c->selectedEvent != NULL) EditRange(c, &c->selectedEvent->amount);
}

void EditorEventInvaderCompleted(EventEditorContext *c)
{
    if (c->selectedEvent != NULL) EditRange(c, &c->selectedEvent->invasion);
}

void EditorEventRouteCompleted(EventEditorContext *c)
{
    if (c->selectedEvent != NULL) EditRange(c, &c->selectedEvent->route);
}

/* Complete typed zero-callee translation of Pharaoh.exe 0x0044A350. */
void EditorEventLinkCompleted(EventEditorContext *c)
{
    ScenarioEvent *e = c->selectedEvent;
    if (e == NULL) return;
    switch (c->editorField) {
        case LinkCompleted: e->onCompleted = c->editorValue; break;
        case LinkRefused: e->onRefusal = c->editorValue; break;
        case LinkTooLate: e->onTooLate = c->editorValue; break;
        case LinkDefeat: e->onDefeat = c->editorValue; break;
        default: break;
    }
}

void EditorEventMonthsCompleted(EventEditorContext *c)
{
    if (c->selectedEvent != NULL) {
        c->selectedEvent->monthsInitial = c->editorValue;
    }
}

void EditorEventPhraseCompleted(EventEditorContext *c)
{
    if (c->selectedEvent != NULL) {
        c->selectedEvent->phraseVariant = (uint8_t)c->editorValue;
    }
}
