#ifndef PHARAOH_SCENARIO_GENERAL_PANEL_LIVE_H
#define PHARAOH_SCENARIO_GENERAL_PANEL_LIVE_H
#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/ui/panel_frame.h"
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/ui/bitmap_font.h"

typedef struct PharaohScenarioGeneralPanelLive {
    const volatile int32_t *origin_x, *origin_y; /* 0x00E38DA8, 0x00E38DA4 */
    const volatile int32_t *focus; /* 0x007056C8 */
    const volatile int32_t *normal_font, *title_font; /* 0x00F56F8C, 0x00F56FB4 */
    const volatile int16_t *scenario_kind, *start_year; /* 0x00784B62, 0x007848D8 */
    const volatile int32_t *initial_funds; /* 0x007848F8 */
    const volatile int32_t *field_784c94; /* 0x00784C94 */
    const volatile int32_t *year_offsets; /* 0x00784C98, 3 dwords */
    const volatile int32_t *field_784ddc; /* 0x00784DDC */
    const volatile int32_t *field_784f08, *field_784f0c; /* 0x00784F08, 0x00784F0C */
    volatile int32_t *text_width; /* 0x00E20778; aliases text drawing state */
    const char *number_suffix; /* 0x0057C048 */
    const PharaohPanelFrameNativeContext *panel;
    const PharaohUiTextLayoutContext *text;
    const PharaohInfoLayoutDrawContext *border;
    const PharaohBitmapTextCenteredNativeContext *number;
    PharaohBitmapTextDrawState *drawing;
    PharaohTextSelection *selection;
    char *scratch_text; /* shared 256-byte formatter buffer */
    const PharaohBitmapFont *(*font_by_id)(void *user, int32_t id); /* pure asset lookup */
    void *user;
} PharaohScenarioGeneralPanelLive;
void pharaoh_scenario_general_panel_live(const PharaohScenarioGeneralPanelLive *c); /* 0x00532920 */
#endif
