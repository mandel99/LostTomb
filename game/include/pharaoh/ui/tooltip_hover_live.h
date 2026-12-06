#ifndef PHARAOH_UI_TOOLTIP_HOVER_LIVE_H
#define PHARAOH_UI_TOOLTIP_HOVER_LIVE_H
#include <stdint.h>
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohTooltipHoverLive {
    uint8_t *redraw; /* 0x00E38DCA */
    uint8_t *window; /* 0x00E38DDA */
    int32_t *mode; /* 0x00E38EAC */
    int32_t *clock_ms; /* 0x00E92E0C */
    int32_t *last_ms; /* 0x00D3A6C8 */
    int32_t *text_id; /* 0x00D3A6E4 */
    int32_t *panel_kind; /* 0x00D3A6C0 */
    int32_t *panel_window; /* 0x00D3A6C4 */
    int32_t *panel_x; /* 0x00D3A6B8 */
    int32_t *panel_y; /* 0x00D3A6B4 */
    int32_t *panel_aux; /* 0x00D3A6BC */
    int32_t *panel_reset; /* 0x00D3A6E0 */
    const int32_t *anchor_x; /* 0x00D3B13C */
    const int32_t *anchor_y; /* 0x00D3B138 */
    const int32_t *anchor_aux; /* 0x00D3B130 */
    const int32_t *focus; /* 0x007056C8 */
    const int32_t *image_focus; /* 0x007056B8 */
    const int32_t *arrow_focus; /* 0x007056B0 */
    const int32_t *submenu_focus; /* 0x00705698 */
    const int32_t *focus_a0; /* 0x007056A0 */
    const int32_t *focus_a8; /* 0x007056A8 */
    const int32_t *focus_9c; /* 0x0070569C */
    const int32_t *flood_suppressed; /* 0x00605A3C */
    const int32_t *flood_focus_available; /* 0x00605A38 */
    const int32_t *city_panel_mode; /* 0x00F53F78 */
    const int32_t *suppress_image_45; /* 0x00E38EBC */
    const int32_t *hover_tile; /* 0x00BCA2C4 */
    const int32_t *overlay; /* 0x00E94E0C */
    const int16_t *walker_grid; /* 0x00B350DC */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const uint32_t *terrain_grid; /* 0x00AF598C */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *advisor; /* 0x00605A44 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint8_t *player_records; /* 0x00EA1870; stride 0x49D8 */
    const uint16_t *festival_counts; /* 0x007848E2, five words */
    const int32_t *building_info_kind; /* 0x00EADD50 */
    const int32_t *building_info_id; /* 0x00EADD6C */
    const int32_t *building_button_text; /* 0x005E0274, indexed 40..54 */
    const int32_t *message_first; /* 0x00E95120 */
    int32_t *message_selected; /* 0x00E951E8 */
    const int32_t *message_count; /* 0x00E951EC */
    const int32_t *menu_record_id; /* 0x00D3B124 */
    const uint8_t *menu_records; /* 0x00E209B8, stride 80, compared word */
    /* Integration adapters call the existing typed owners with live contexts. */
    int32_t (*empire_resource)(void *, uint8_t *); /* 0x004C9340 */
    int32_t (*editor_resource)(void *, uint8_t *); /* 0x004C95D0 */
    int32_t (*briefing_resource)(void *); /* 0x004C92A0 */
    void *user;
} PharaohTooltipHoverLive;
/* Native 0x005E0274: tooltip text of the building info image buttons, read
   for the focus 40..54; the entries below 40 are zero. */
extern const int32_t pharaoh_tooltip_building_button_text[55];
int32_t pharaoh_tooltip_handle_hover_live(PharaohTooltipHoverLive *c); /* 0x004C8750 */
#endif
