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
    const uint8_t *royal_tomb_tool; /* 0x006DE514, the royal tomb placement tool */
    const uint8_t *game_paused; /* 0x00E38E60, the P key's pause byte */
    const int16_t *kingdom_fixed; /* 0x00784B60, scenario metadata */
    const int32_t *pixel_mode; /* 0x00E92DFC */
    const int32_t *time_limit; /* 0x00784C48, scenario metadata survival_mode */
    const int32_t *survival_limit; /* 0x00784C50, scenario metadata deadline_mode */
    const int32_t *deadline_year; /* 0x0078D7B8 */
    const int32_t *current_year; /* 0x0078D7BC */
    const int32_t *current_month; /* 0x0078D7C0 */
    const int32_t *allow_all; /* 0x00605A0C, the -debug every-building cell */
    const int32_t *debug_stats; /* 0x00F53F70, read only here: no writer */
    const int32_t *debug_effect; /* 0x00605A00, -debug Ctrl+J */
    const int32_t *debug_argument; /* 0x00605A04, -debug Ctrl+H */
    const int32_t *debug_god; /* 0x00605A08, -debug Ctrl+G */
} PharaohCityMissionStatusContext;

/* Complete typed C native 0x0051F790. It reads the current player's
   happiness view, countdown_active and prosperity_cap. */
void pharaoh_city_draw_mission_status(const PharaohCityMissionStatusContext *);

#endif
