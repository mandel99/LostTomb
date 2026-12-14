#pragma once

#include "events/EventQueries.h"

#include <stdbool.h>
#include <stdint.h>

enum EditorChoiceHandler {
    EditorChooseType,
    EditorChooseSubtype,
    EditorChooseMonth,
    EditorChooseReasonCompleted,
    EditorChooseReasonRefused,
    EditorChooseReasonTooLate,
    EditorChooseReasonDefeat,
    EditorChooseItem,
    EditorChoosePhrase
};

enum EditorNumericHandler {
    EditorNumberYear,
    EditorNumberAmount,
    EditorNumberInvader,
    EditorNumberRoute,
    EditorNumberLink,
    EditorNumberMonths,
    EditorNumberPhrase
};

typedef void (*EditorOpenListFunction)(void *userData, int32_t x,
    int32_t y, int32_t count, int32_t languageGroup, bool keepItems,
    enum EditorChoiceHandler handler, int32_t rows, int16_t *target);
typedef void (*EditorSetTypeFunction)(
    void *userData, ScenarioEvent *event, int32_t type);
typedef int32_t (*EditorEventQueryFunction)(
    void *userData, const ScenarioEvent *event);
typedef bool (*EditorResourceQueryFunction)(void *userData,
    const ScenarioEvent *event, int32_t resource);
typedef int32_t (*EditorResourceListFunction)(void *userData,
    const ScenarioEvent *event, int32_t *items);
typedef void (*EditorOpenNumericFunction)(void *userData, int32_t x,
    int32_t y, int16_t *target, enum EditorNumericHandler handler);
typedef void (*EditorOpenPhraseListFunction)(void *userData,
    int32_t x, int32_t y, int32_t count, int32_t languageGroup,
    uint8_t *target, enum EditorChoiceHandler handler);

typedef struct EventEditorContext {
    ScenarioEvent *selectedEvent;
    int16_t editorValue;
    int16_t editorField;
    uint8_t editorPhrase;
    int32_t displayMode;
    int32_t buttonParameter;
    uint8_t mummyAllowed;
    bool redrawRequested;
    int32_t *selectItems;
    EditorOpenListFunction openList;
    EditorSetTypeFunction setType;
    EditorEventQueryFunction subtypeCount;
    EditorEventQueryFunction subtypeGroup;
    EditorEventQueryFunction hasSubtype;
    EditorEventQueryFunction showsResource;
    EditorEventQueryFunction resourceMin;
    EditorEventQueryFunction resourceMax;
    EditorEventQueryFunction resourceGroup;
    EditorEventQueryFunction hasChain;
    EditorEventQueryFunction hasFollowup;
    EditorEventQueryFunction typeChains;
    EditorResourceQueryFunction resourceInRange;
    EditorResourceListFunction resourceList;
    EditorOpenNumericFunction openNumericInput;
    EditorOpenPhraseListFunction openPhraseList;
    void *userData;
} EventEditorContext;

void EditorEventTypeChosen(EventEditorContext *context);
void EditorEventPhraseChosen(EventEditorContext *context);
void EditorEventTypeButton(EventEditorContext *context);
void EditorEventSubtypeChosen(EventEditorContext *context);
void EditorEventSubtypeButton(EventEditorContext *context);
void EditorEventMonthChosen(EventEditorContext *context);
void EditorEventMonthButton(EventEditorContext *context);
void EditorEventYearButton(EventEditorContext *context);
void EditorEventAmountButton(EventEditorContext *context);
void EditorEventInvaderButton(EventEditorContext *context);
void EditorEventRouteButton(EventEditorContext *context);
void EditorEventLinkButton(EventEditorContext *context);
void EditorEventTriggerButton(EventEditorContext *context);
void EditorEventSenderButton(EventEditorContext *context);
void EditorEventMonthsButton(EventEditorContext *context);
void EditorEventPhraseButton(EventEditorContext *context);
void EditorEventAttackTargetButton(EventEditorContext *context);
void EditorEventReasonCompletedChosen(EventEditorContext *context);
void EditorEventReasonCompletedButton(EventEditorContext *context);
void EditorEventReasonRefusedChosen(EventEditorContext *context);
void EditorEventReasonRefusedButton(EventEditorContext *context);
void EditorEventReasonTooLateChosen(EventEditorContext *context);
void EditorEventReasonTooLateButton(EventEditorContext *context);
void EditorEventReasonDefeatChosen(EventEditorContext *context);
void EditorEventReasonDefeatButton(EventEditorContext *context);
void EditorEventItemChosen(EventEditorContext *context);
void EditorEventItemButton(EventEditorContext *context);
void EditorEventYearCompleted(EventEditorContext *context);
void EditorEventAmountCompleted(EventEditorContext *context);
void EditorEventInvaderCompleted(EventEditorContext *context);
void EditorEventRouteCompleted(EventEditorContext *context);
void EditorEventLinkCompleted(EventEditorContext *context);
void EditorEventMonthsCompleted(EventEditorContext *context);
void EditorEventPhraseCompleted(EventEditorContext *context);
