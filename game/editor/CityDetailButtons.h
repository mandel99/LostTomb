#pragma once

#include <stdint.h>

#include "commerce/EmpireQueries.h"

enum {
    EditorCityCount = 200,
    EditorResourceCount = 35
};

/* One empire map object (0x0077F748, stride 98) as the city editor sees it. */
typedef union EditorCityRecord {
    uint8_t bytes[98];
    EmpireObjectRecord object;
} EditorCityRecord;

typedef void (*EditorCityCompletion)(void);

typedef struct EditorCityDetailState {
    EditorCityRecord *cities; /* 0x0077F748 */
    int32_t selectedCity; /* 0x0077591C */
    int32_t cursorY; /* 0x00E38DAC */
    uint8_t alternateText; /* 0x00E39088 */
    int32_t selectionActive; /* 0x005D2A2C */
    uint8_t currentWindow; /* 0x00E38DDA */
    uint8_t redrawRequested; /* 0x00E38DCA */
    uint32_t *resources; /* 0x00705650, 16 entries */
    void (*selectListOpen)(void *userData, int32_t x, int32_t y, /* 0x00403C00 */
        int32_t count, int32_t group, int32_t textBase, uint8_t *target8,
        int16_t *target16, int32_t *target32, int32_t use, int32_t targetKind,
        uint8_t keepItems, void *onChoose, uint8_t inEditor, int32_t rows,
        int32_t heading);
    void (*numericShow)(void *userData, int32_t x, int32_t y, /* 0x00403790 */
        int32_t width, uint8_t *target8, int16_t *target16, int32_t *target32,
        int32_t mode);
    void (*numericShowInt8)(void *userData, int32_t x, int32_t y, /* 0x004038E0 */
        uint8_t *target, EditorCityCompletion completion);
    EditorCityCompletion routeClamp; /* 0x004084B0, completion of the route input */
    int32_t (*tradeAmount)(void *userData, int32_t city, /* 0x00444A00 */
        int32_t resource);
    int32_t (*citySells)(void *userData, int32_t city, /* 0x00443000 */
        int32_t resource);
    int32_t (*cityBuys)(void *userData, int32_t city, /* 0x00443040 */
        int32_t resource);
    void (*permissionSet)(void *userData, int32_t city, /* 0x00444A40 */
        int32_t resource, int32_t value);
    void *userData;
} EditorCityDetailState;

void EditorCityOpenName(EditorCityDetailState *state); /* 0x004082D0 */
void EditorCityOpenText(EditorCityDetailState *state); /* 0x00408340 */
void EditorCityCycleType(EditorCityDetailState *state); /* 0x004083F0 */
void EditorCityOpenAltText(EditorCityDetailState *state); /* 0x00408440 */
void EditorCityOpenRoute(EditorCityDetailState *state); /* 0x004084E0 */
void EditorCityOpenValue(EditorCityDetailState *state); /* 0x004085B0 */
void EditorCityOpenInvasionPath(EditorCityDetailState *state); /* 0x00408A00 */
void EditorCityOpenInvasionYears(EditorCityDetailState *state); /* 0x00408A60 */
void EditorCityNormalizePermissions(
    EditorCityDetailState *state);
void EditorCityShowResources(EditorCityDetailState *state);
