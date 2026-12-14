#pragma once

#include "events/EventQueries.h"
#include "military/ArmyUpdate.h"
#include "walker/RecordQueries.h"

typedef struct TextSelection TextSelection;

#include <stdbool.h>
#include <stdint.h>
#include "military/FormationRecord.h"

/* The native event object 0x00785D70 holds 150 slots; append stops at 140. */
enum { EditorEventCapacity = 140, EditorEventSlots = 150 };

typedef struct EditorEventList {
    int32_t count;                 /* 0x00785D70 */
    ScenarioEvent events[EditorEventSlots];
    int32_t selected;              /* object +0x48AC */
    int32_t firstVisible;         /* object +0x48B0 */
    int32_t currentYear;          /* 0x0078D7BC */
    int16_t scenarioStartYear;   /* 0x007848D8 */
    int32_t currentMonth;         /* 0x0078D7C0, compared as a DWORD */
    /* An invasion event stays referenced while a formation or a ship walker
     * of that invasion is alive. */
    const FormationRecord *formations;      /* 0x00BCB9C8, 50 records */
    const WalkerRecord *walkers;     /* 0x00BCD5F8, 2000 records */
    /* Status log 0x004CE6E0 of the message 0x005DA174 with no detail. */
    void (*capacityWarning)(void *userData);
    void *userData;
} EditorEventList;

/* The event list window's native cells. */
typedef struct EditorEventListWindow {
    EditorEventList *list;      /* 0x00785D70 */
    int32_t *previousWindow;          /* 0x00785D6C */
    uint8_t *currentWindow;           /* 0x00E38DDA */
    uint8_t *redrawRequested;         /* 0x00E38DCA */
    const int32_t *buttonParameter;   /* 0x00D3B198 */
} EditorEventListWindow;

ScenarioEvent *EditorEventInitialize(
    ScenarioEvent *event);
void EditorEventResetInvasionData(ScenarioEvent *event);
void EditorEventReset(ScenarioEvent *event);
bool EditorEventDue(const EditorEventList *list,
    const ScenarioEvent *event, bool ignoreFlags);
ScenarioEvent *EditorEventAppend(
    EditorEventList *list, bool limited);
bool EditorEventErase(EditorEventList *list, int32_t index);
void EditorEventListScroll(const EditorEventListWindow *w); /* 0x00448520 */
void EditorEventSelectVisible(const EditorEventListWindow *w); /* 0x00448560 */
void EditorEventCreate(EditorEventList *list); /* 0x00448590 */
void EditorEventDeleteSelected(EditorEventList *list); /* 0x00448620 */
void EditorEventOpenDetail(const EditorEventListWindow *w); /* 0x00448CA0 */
const char *EditorEventTypeName(TextSelection *selection,
    int32_t type);
