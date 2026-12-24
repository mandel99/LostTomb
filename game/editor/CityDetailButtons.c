#include "editor/CityDetailButtons.h"

#include <stddef.h>

enum {
    CityEditing = 10, /* cityTypeCountdown while a city field is edited */
    ResourceFirst = 1,
    ResourceEnd = 36,
    WindowResourceSelection = 0x24
};

_Static_assert(offsetof(EmpireObjectRecord, textAlign) == 19 &&
    offsetof(EmpireObjectRecord, cityType) == 24 &&
    offsetof(EmpireObjectRecord, nameId) == 25 &&
    offsetof(EmpireObjectRecord, routeId) == 26 &&
    offsetof(EmpireObjectRecord, costToOpen) == 28 &&
    offsetof(EmpireObjectRecord, cityTypeCountdown) == 51 &&
    offsetof(EmpireObjectRecord, invasionPathId) == 60 &&
    offsetof(EmpireObjectRecord, invasionYears) == 61,
    "native editor city fields");
_Static_assert(sizeof(EditorCityRecord) == 98,
    "native editor city record size");

static EditorCityRecord *SelectedCity(
    EditorCityDetailState *state)
{
    return &state->cities[state->selectedCity];
}

static int32_t BeginEdit(EditorCityDetailState *state,
    EditorCityRecord **city)
{
    *city = SelectedCity(state);
    if ((*city)->object.inUse == 0) return 0;
    (*city)->object.cityTypeCountdown = CityEditing;
    state->selectionActive = 0;
    return 1;
}

/* 0x00403C00 with the editor's text-list arguments: no item base, no
   16/32-bit targets, byte target kind 1, all rows and no heading. */
static void OpenTextList(EditorCityDetailState *state,
    int32_t x, int32_t y, int32_t count, int32_t group, uint8_t *target)
{
    state->selectListOpen(state->userData, x, y, count, group, 0, target,
        NULL, NULL, 0, 1, 0, NULL, 0, -1, 0);
    state->redrawRequested = 1;
}

/* 0x00403790 for one-byte city fields at x 453. */
static void OpenCityByte(EditorCityDetailState *state, uint8_t *target)
{
    state->numericShow(state->userData, 453, state->cursorY - 314, 1, target,
        NULL, NULL, 0);
    state->redrawRequested = 1;
}

void EditorCityOpenName(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    OpenTextList(state, 443, state->cursorY - 314, 7, 39,
        &city->object.cityType);
}

void EditorCityOpenText(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    OpenTextList(state, 20, state->cursorY - 534, 66,
        state->alternateText != 0 ? 21 : 195, &city->object.nameId);
}

void EditorCityCycleType(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    city->object.textAlign = (uint8_t)(city->object.textAlign + 1u);
    if (city->object.textAlign >= 4u) city->object.textAlign = 0;
    state->redrawRequested = 1;
}

void EditorCityOpenAltText(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    OpenTextList(state, 373, state->cursorY - 534, 17, 196,
        &city->object.nameId);
}

void EditorCityOpenRoute(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    state->numericShowInt8(state->userData, 453, state->cursorY - 314,
        &city->object.routeId, state->routeClamp);
    state->redrawRequested = 1;
}

void EditorCityOpenValue(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    state->numericShow(state->userData, 653, state->cursorY - 314, 2, NULL,
        &city->object.costToOpen, NULL, 0);
    state->redrawRequested = 1;
}

void EditorCityOpenInvasionPath(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (BeginEdit(state, &city)) OpenCityByte(state, &city->object.invasionPathId);
}

void EditorCityOpenInvasionYears(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (BeginEdit(state, &city)) OpenCityByte(state, &city->object.invasionYears);
}

/* Complete C translation of Pharaoh.exe 0x00444A80. */
void EditorCityNormalizePermissions(
    EditorCityDetailState *state)
{
    for (int32_t cityIndex = 0;
         cityIndex < EditorCityCount; ++cityIndex) {
        EditorCityRecord *city = &state->cities[cityIndex];
        if (city->object.inUse == 0 ||
            city->object.kind != EmpireObjectCity) continue;

        int32_t total = 0;
        for (int32_t resource = ResourceFirst;
             resource < ResourceEnd; ++resource) {
            total += state->tradeAmount(state->userData, cityIndex,
                resource);
        }
        if (total == 0) {
            for (int32_t resource = ResourceFirst;
                 resource < ResourceEnd; ++resource) {
                state->permissionSet(state->userData, cityIndex,
                    resource, 2);
            }
        }
        for (int32_t resource = ResourceFirst;
             resource < ResourceEnd; ++resource) {
            if (state->citySells(state->userData, cityIndex, resource) == 0 &&
                state->cityBuys(state->userData, cityIndex, resource) == 0) {
                state->permissionSet(state->userData, cityIndex,
                    resource, 0);
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00408540. */
void EditorCityShowResources(EditorCityDetailState *state)
{
    int32_t count = 0;
    state->currentWindow = WindowResourceSelection;
    EditorCityNormalizePermissions(state);
    for (int32_t resource = ResourceFirst;
         resource < ResourceEnd; ++resource) {
        if (state->citySells(state->userData, state->selectedCity,
                resource) != 0 ||
            state->cityBuys(state->userData, state->selectedCity,
                resource) != 0) {
            state->resources[count++] = (uint32_t)resource;
        }
    }
    while (count < 16) state->resources[count++] = UINT32_MAX;
    state->redrawRequested = 1;
}
