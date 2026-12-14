#include "editor/CityRouteButtons.h"
#include "editor/EmpireEditorToolIds.h"
#include "commerce/EmpireQueries.h"

enum {
    RouteLimit = 20,
    RouteFirstEditable = 1,
    RouteInputX = 453,
    RouteInputYOffset = 314,
    PermissionStateMax = 3
};

void EditorRouteOpenSelection(EditorCityRouteState *state)
{
    state->openInt32(state->userData, RouteInputX,
        (int32_t)((uint32_t)state->cursorY - RouteInputYOffset),
        &state->selectedRoute,
        EditorRouteSelect);
}

void EditorRouteOpenSpacing(EditorCityRouteState *state)
{
    state->openUint8(state->userData, RouteInputX,
        (int32_t)((uint32_t)state->cursorY - RouteInputYOffset),
        &state->routes[state->selectedRoute].spacing,
        EditorRouteRebuild);
}

void EditorRouteRemove(EditorCityRouteState *state)
{
    EditorRoute *route = &state->routes[state->selectedRoute];
    route->pointCount = 0;
    route->sampleCount = 0;
    if (state->selectedRoute > RouteFirstEditable) {
        --state->selectedRoute;
    }
    state->redrawRequested = 1;
}

void EditorRouteToggleKind(EditorCityRouteState *state)
{
    EditorRoute *route = &state->routes[state->selectedRoute];
    route->kind = (uint8_t)(1u + (route->kind == EmpireRouteLand));
    state->routeEditActive = 0;
    state->redrawRequested = 1;
}

void EditorRouteSelectionCompleted(
    EditorCityRouteState *state)
{
    if (state->selectedRoute < RouteFirstEditable ||
        state->selectedRoute >= RouteLimit) {
        state->selectedRoute = RouteFirstEditable;
        return;
    }
    EditorRoute *route = &state->routes[state->selectedRoute];
    if (route->pointCount <= 1u) {
        route->enabled = 0;
    }
    if (route->enabled == 0u) {
        route->pointCount = 0;
        route->sampleCount = 0;
        state->empireTool = EmpireEditorToolNewRoute;
    }
}

void EditorRouteSelectModeImage(
    EditorCityRouteState *state)
{
    const uint32_t parameter = state->buttonParameter;
    state->redrawRequested = 1;
    state->currentBuildingKind = (int32_t)parameter;
    const uint32_t index = parameter <= 3 ? parameter : 4;
    const int32_t image = state->modeImages[index];
    state->routeEditActive = 0;
    state->selectedImage = image;
}

void EditorRouteCyclePermission(
    EditorCityRouteState *state)
{
    const int32_t kind = state->permissionKinds[state->buttonParameter];
    int32_t value = (int32_t)((uint32_t)state->permissionGet(state->userData,
        state->selectedCity, kind) + 1u);
    if (value > PermissionStateMax) {
        value = 0;
    }
    state->permissionSet(state->userData, state->selectedCity, kind, value);
    state->redrawRequested = 1;
}

void EditorCityRouteClamp(EditorCityRouteState *state)
{
    EmpireObjectRecord *city = &state->cities[state->selectedCity];
    if (city->routeId >= RouteLimit) {
        city->routeId = RouteLimit - 1;
    }
}
