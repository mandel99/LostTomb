#ifndef PHARAOH_UI_CITY_MISSION_STATUS_H
#define PHARAOH_UI_CITY_MISSION_STATUS_H

#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/ui/panel_frame.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/scenario/scenario_init_custom.h"

typedef struct PharaohCityMissionStatusContext {
    const PharaohUiTextLayoutContext *text;
    const PharaohBitmapFont *small_font, *normal_font;
    const int32_t *small_font_id; /* 0x00F56F84 */
    const int32_t *normal_font_id; /* 0x00F56F8C */
    PharaohGraphicsPrimitives *graphics;
    const PharaohPanelFrameNativeContext *panel;
    const PharaohCityViewState *view;
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const uint8_t *tomb_placement_006de514; /* 0x006DE514 */
    const uint8_t *paused_00e38e60; /* 0x00E38E60 */
    const uint16_t *campaign_gate_00784b60; /* 0x00784B60 */
    const int32_t *pixel_mode_00e92dfc; /* 0x00E92DFC */
    const int32_t *time_limit_00784c48; /* 0x00784C48 */
    const int32_t *survival_limit_00784c50; /* 0x00784C50 */
    const int32_t *base_year_0078d7b8; /* 0x0078D7B8 */
    const int32_t *year_0078d7bc; /* 0x0078D7BC */
    const int32_t *month_0078d7c0; /* 0x0078D7C0 */
    const int32_t *allow_all_00605a0c; /* 0x00605A0C */
    const int32_t *debug_stats_00f53f70; /* 0x00F53F70 */
    const int32_t *event_kind_00605a00; /* 0x00605A00 */
    const int32_t *event_level_00605a04; /* 0x00605A04 */
    const int32_t *event_id_00605a08; /* 0x00605A08 */
} PharaohCityMissionStatusContext;

/* Complete typed C native 0x0051F790. Player DWORD views at +0x10,
   +0x44D0 and +0x46A8 are width observations, not new canonical field types. */
void pharaoh_city_draw_mission_status(const PharaohCityMissionStatusContext *);

#endif
