#pragma once

#include <stdint.h>

#include "scenario/ScenarioInitCustom.h"

/* The native dialog opener 0x004264D0 receives the accept callback itself;
 * the values are those native callback addresses. */
enum EditorDialogAction {
    EditorDialogAcknowledge = 0x0051F780,
    EditorDialogConfirmCityPayment = 0x004022D0
};

typedef struct SelectionPopupRequest {
    int32_t x;
    int32_t y;
    int32_t count;
    int32_t languageGroup;
    int32_t firstText;
    uint8_t *byteDestination;
    int16_t *wordDestination;
    int32_t *dwordDestination;
    int32_t postAction;
    int32_t storageWidth;
    int32_t preserveMapping;
    int32_t completion;
    int32_t alternateMode;
    int32_t rows;
    int32_t disableEdges;
} SelectionPopupRequest;

#pragma pack(push, 1)
typedef struct EditorEmpireCity {
    uint8_t routeId;
    uint8_t state;
    uint8_t reservedBeforeCost[72];
    int16_t cost;
    uint8_t reservedAfterCost[30];
} EditorEmpireCity;
#pragma pack(pop)

typedef struct EditorPopupState {
    EditorEmpireCity *cities; /* 0x0077DE04 */
    uint32_t selectedCity; /* 0x00784F18 */
    uint32_t selectedPlayer; /* 0x00EAAC28 */
    uint8_t familyExists; /* 0x00D3B439 */
    uint32_t alternateMode; /* 0x00605A54 */
    uint32_t selectionActive; /* 0x00605A58 */
    int16_t wordChoice; /* 0x00784B62 */
    int32_t alternateChoice; /* 0x00784F08 */
    int32_t categoryChoice; /* 0x00784F0C */
    uint32_t popupResult; /* 0x0070570C */
    uint8_t redrawRequested; /* 0x00E38DCA */
    uint8_t currentWindow; /* 0x00E38DDA */
    uint8_t previousWindow; /* 0x00605958, low byte */
    const ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const uint8_t *routeKinds;    /* 0x007770F0, BYTE per 0x144-byte route */
    void (*applyFinance)(void *userData, int32_t player, int32_t amount); /* 0x004E9680 */
    void (*refreshFinance)(void *userData); /* 0x00404350 */
    void (*refreshCity)(void *userData); /* 0x004051A0 */
    void (*showDialog)(void *userData, int32_t message,
        enum EditorDialogAction action, int32_t style); /* 0x004264D0 */
    void (*openSelection)(void *userData,
        SelectionPopupRequest request); /* 0x00403C00 */
    void *userData;
} EditorPopupState;

void EditorConfirmCityPayment(EditorPopupState *state);
void EditorRequestCityPayment(EditorPopupState *state);
void EditorOpenWordChoice(EditorPopupState *state);
void EditorOpenAlternateChoice(EditorPopupState *state);
void EditorOpenCategoryChoice(EditorPopupState *state);
void EditorOpenAlternateChoiceFromFirst(EditorPopupState *state); /* 0x004092B0 */
void EditorOpenAlternateChoiceFromSecond(EditorPopupState *state); /* 0x00409300 */
