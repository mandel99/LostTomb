#ifndef PHARAOH_EDITOR_CITY_ROUTE_BUTTONS_H
#define PHARAOH_EDITOR_CITY_ROUTE_BUTTONS_H

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/editor/route_geometry.h"

#include <stdint.h>

enum PharaohEditorRouteNumericHandler {
    PHARAOH_EDITOR_ROUTE_SELECT,
    PHARAOH_EDITOR_ROUTE_REBUILD
};

typedef struct PharaohEditorCityRouteState {
    PharaohEditorRoute *routes; /* 0x00776FB0 */
    PharaohEmpireObjectRecord *cities; /* 0x0077F748 */
    int32_t selected_route; /* 0x005D2A30 */
    int32_t selected_city; /* 0x0077591C */
    int32_t cursor_y; /* 0x00E38DAC */
    int32_t route_edit_active; /* 0x005D2A2C */
    int32_t empire_tool; /* 0x00775928, PharaohEmpireEditorTool */
    uint32_t button_parameter; /* 0x00D3B198 */
    int32_t current_building_kind; /* 0x00775920 */
    int32_t selected_image; /* 0x00775924 */
    /* Images 0x00F56A14, 0x00F5682C, 0x00F569BC, 0x00F569A4 and 0x00F569AC. */
    int32_t mode_images[5];
    const int32_t *permission_kinds; /* 0x00705650 */
    uint8_t current_screen; /* 0x00E38DDA */
    uint8_t redraw_requested; /* 0x00E38DCA */
    /* 0x00403800 */
    void (*open_int32)(void *user_data, int32_t x, int32_t y,
        int32_t *target, enum PharaohEditorRouteNumericHandler handler);
    /* 0x004038E0 */
    void (*open_uint8)(void *user_data, int32_t x, int32_t y,
        uint8_t *target, enum PharaohEditorRouteNumericHandler handler);
    /* 0x00444A00 */
    int32_t (*permission_get)(void *user_data, int32_t city, int32_t kind);
    /* 0x00444A40 */
    void (*permission_set)(void *user_data, int32_t city, int32_t kind,
        int32_t value);
    void *user_data;
} PharaohEditorCityRouteState;

void pharaoh_editor_route_open_selection(PharaohEditorCityRouteState *state);
void pharaoh_editor_route_open_spacing(PharaohEditorCityRouteState *state);
void pharaoh_editor_route_remove(PharaohEditorCityRouteState *state);
void pharaoh_editor_route_toggle_kind(PharaohEditorCityRouteState *state);
void pharaoh_editor_route_selection_completed(
    PharaohEditorCityRouteState *state);
void pharaoh_editor_route_select_mode_image(
    PharaohEditorCityRouteState *state);
void pharaoh_editor_route_cycle_permission(
    PharaohEditorCityRouteState *state);
void pharaoh_editor_city_route_clamp(PharaohEditorCityRouteState *state);

#endif
