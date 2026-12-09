#ifndef PHARAOH_EDITOR_EVENT_LIST_H
#define PHARAOH_EDITOR_EVENT_LIST_H

#include "pharaoh/events/event_queries.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohTextSelection PharaohTextSelection;

#include <stdbool.h>
#include <stdint.h>

/* The native event object 0x00785D70 holds 150 slots; append stops at 140. */
enum { PHARAOH_EDITOR_EVENT_CAPACITY = 140, PHARAOH_EDITOR_EVENT_SLOTS = 150 };

typedef struct PharaohEditorEventList {
    int32_t count;                 /* 0x00785D70 */
    PharaohScenarioEvent events[PHARAOH_EDITOR_EVENT_SLOTS];
    int32_t selected;              /* object +0x48AC */
    int32_t first_visible;         /* object +0x48B0 */
    int32_t current_year;          /* 0x0078D7BC */
    int16_t scenario_start_year;   /* 0x007848D8 */
    int32_t current_month;         /* 0x0078D7C0, compared as a DWORD */
    /* An invasion event stays referenced while a formation or a ship walker
     * of that invasion is alive. */
    const PharaohArmyFormation *formations;      /* 0x00BCB9C8, 50 records */
    const PharaohWalkerQueryRecord *walkers;     /* 0x00BCD5F8, 2000 records */
    /* Status log 0x004CE6E0 of the message 0x005DA174 with no detail. */
    void (*capacity_warning)(void *user_data);
    void *user_data;
} PharaohEditorEventList;

/* The event list window's native cells. */
typedef struct PharaohEditorEventListWindow {
    PharaohEditorEventList *list;      /* 0x00785D70 */
    int32_t *previous_window;          /* 0x00785D6C */
    uint8_t *current_window;           /* 0x00E38DDA */
    uint8_t *redraw_requested;         /* 0x00E38DCA */
    const int32_t *button_parameter;   /* 0x00D3B198 */
} PharaohEditorEventListWindow;

PharaohScenarioEvent *pharaoh_editor_event_initialize(
    PharaohScenarioEvent *event);
void pharaoh_editor_event_reset_invasion_data(PharaohScenarioEvent *event);
void pharaoh_editor_event_reset(PharaohScenarioEvent *event);
bool pharaoh_editor_event_due(const PharaohEditorEventList *list,
    const PharaohScenarioEvent *event, bool ignore_flags);
PharaohScenarioEvent *pharaoh_editor_event_append(
    PharaohEditorEventList *list, bool limited);
bool pharaoh_editor_event_erase(PharaohEditorEventList *list, int32_t index);
void pharaoh_editor_event_list_scroll(const PharaohEditorEventListWindow *w); /* 0x00448520 */
void pharaoh_editor_event_select_visible(const PharaohEditorEventListWindow *w); /* 0x00448560 */
void pharaoh_editor_event_create(PharaohEditorEventList *list); /* 0x00448590 */
void pharaoh_editor_event_delete_selected(PharaohEditorEventList *list); /* 0x00448620 */
void pharaoh_editor_event_open_detail(const PharaohEditorEventListWindow *w); /* 0x00448CA0 */
const char *pharaoh_editor_event_type_name(PharaohTextSelection *selection,
    int32_t type);

#endif
