#pragma once

#include "commerce/EmpireQueries.h"
#include "editor/RouteGeometry.h"

#include <stdint.h>

enum EditorRouteNumericHandler {
    EditorRouteSelect,
    EditorRouteRebuild
};

typedef struct EditorCityRouteState {
    EditorRoute *routes; /* 0x00776FB0 */
    EmpireObjectRecord *cities; /* 0x0077F748 */
    int32_t selectedRoute; /* 0x005D2A30 */
    int32_t selectedCity; /* 0x0077591C */
    int32_t cursorY; /* 0x00E38DAC */
    int32_t routeEditActive; /* 0x005D2A2C */
    int32_t empireTool; /* 0x00775928, EmpireEditorToolContext */
    uint32_t buttonParameter; /* 0x00D3B198 */
    int32_t currentBuildingKind; /* 0x00775920 */
    int32_t selectedImage; /* 0x00775924 */
    /* Images 0x00F56A14, 0x00F5682C, 0x00F569BC, 0x00F569A4 and 0x00F569AC. */
    int32_t modeImages[5];
    const int32_t *permissionKinds; /* 0x00705650 */
    uint8_t currentScreen; /* 0x00E38DDA */
    uint8_t redrawRequested; /* 0x00E38DCA */
    /* 0x00403800 */
    void (*openInt32)(void *userData, int32_t x, int32_t y,
        int32_t *target, enum EditorRouteNumericHandler handler);
    /* 0x004038E0 */
    void (*openUint8)(void *userData, int32_t x, int32_t y,
        uint8_t *target, enum EditorRouteNumericHandler handler);
    /* 0x00444A00 */
    int32_t (*permissionGet)(void *userData, int32_t city, int32_t kind);
    /* 0x00444A40 */
    void (*permissionSet)(void *userData, int32_t city, int32_t kind,
        int32_t value);
    void *userData;
} EditorCityRouteState;

void EditorRouteOpenSelection(EditorCityRouteState *state);
void EditorRouteOpenSpacing(EditorCityRouteState *state);
void EditorRouteRemove(EditorCityRouteState *state);
void EditorRouteToggleKind(EditorCityRouteState *state);
void EditorRouteSelectionCompleted(
    EditorCityRouteState *state);
void EditorRouteSelectModeImage(
    EditorCityRouteState *state);
void EditorRouteCyclePermission(
    EditorCityRouteState *state);
void EditorCityRouteClamp(EditorCityRouteState *state);
