#include "editor/CityDetailButtons.h"

#include <stddef.h>

enum {
    CityKind = 0,
    CityInUse = 1,
    CityTextAlign = 19, /* text 86: left, top, right, bottom */
    CityName = 24,
    CityText = 25,
    CityRoute = 26,
    CityValue = 28,
    CityInvasionPath = 60,
    CityInvasionYears = 61,
    CityEditState = 51,
    CityEditing = 10,
    ResourceFirst = 1,
    ResourceEnd = 36,
    WindowResourceSelection = 0x24
};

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
    if ((*city)->bytes[CityInUse] == 0) return 0;
    (*city)->bytes[CityEditState] = CityEditing;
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
        city->bytes + CityName);
}

void EditorCityOpenText(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    OpenTextList(state, 20, state->cursorY - 534, 66,
        state->alternateText != 0 ? 21 : 195, city->bytes + CityText);
}

void EditorCityCycleType(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    city->bytes[CityTextAlign] = (uint8_t)(city->bytes[CityTextAlign] + 1u);
    if (city->bytes[CityTextAlign] >= 4u) city->bytes[CityTextAlign] = 0;
    state->redrawRequested = 1;
}

void EditorCityOpenAltText(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    OpenTextList(state, 373, state->cursorY - 534, 17, 196,
        city->bytes + CityText);
}

void EditorCityOpenRoute(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    state->numericShowInt8(state->userData, 453, state->cursorY - 314,
        city->bytes + CityRoute, state->routeClamp);
    state->redrawRequested = 1;
}

void EditorCityOpenValue(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (!BeginEdit(state, &city)) return;
    state->numericShow(state->userData, 653, state->cursorY - 314, 2, NULL,
        (int16_t *)(void *)(city->bytes + CityValue), NULL, 0);
    state->redrawRequested = 1;
}

void EditorCityOpenInvasionPath(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (BeginEdit(state, &city)) OpenCityByte(state, city->bytes + CityInvasionPath);
}

void EditorCityOpenInvasionYears(EditorCityDetailState *state)
{
    EditorCityRecord *city;
    if (BeginEdit(state, &city)) OpenCityByte(state, city->bytes + CityInvasionYears);
}

/* Complete C translation of Pharaoh.exe 0x00444A80. */
void EditorCityNormalizePermissions(
    EditorCityDetailState *state)
{
    for (int32_t cityIndex = 0;
         cityIndex < EditorCityCount; ++cityIndex) {
        EditorCityRecord *city = &state->cities[cityIndex];
        if (city->bytes[CityInUse] == 0 ||
            city->bytes[CityKind] != 1) continue;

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
