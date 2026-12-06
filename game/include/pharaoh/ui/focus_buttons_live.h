#ifndef PHARAOH_UI_FOCUS_BUTTONS_LIVE_H
#define PHARAOH_UI_FOCUS_BUTTONS_LIVE_H
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/ui/main_menu.h"

typedef struct PharaohLiveTwoButtonFocus {
    const int32_t *focus; /* 0x007056C8 */
    int32_t *previous_focus; /* 0x005F825C */
    const int32_t *panel_x; /* 0x00F53F0C */
    const int32_t *panel_y; /* 0x00F53F08 */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const PharaohInfoLayoutDrawContext *layout;
} PharaohLiveTwoButtonFocus;
void pharaoh_ui_two_button_focus_refresh(const PharaohLiveTwoButtonFocus *); /* 0x005271F0 */

typedef struct PharaohLiveActionPosition {
    int16_t x,y;
    uint8_t reserved[0x4c];
} PharaohLiveActionPosition;
_Static_assert(sizeof(PharaohLiveActionPosition)==0x50,"native position stride");

typedef struct PharaohLiveActionButtons {
    const uint8_t *enabled_mask; /* 0x00D3B186 */
    const int32_t *selected_position; /* 0x00D3B124 */
    const PharaohLiveActionPosition *positions; /* 0x00E209BE, stride 0x50 */
    const int32_t *font; /* 0x00F56F8C */
    const int32_t *focus; /* 0x007056C8 */
    const PharaohMenuRect *rect1; /* 0x005E02C0 */
    const PharaohMenuRect *rect2; /* 0x005E02DC */
    const PharaohMenuRect *rect3; /* 0x005E02F8 */
    const PharaohMenuRenderer *renderer;
} PharaohLiveActionButtons;
void pharaoh_ui_action_buttons_draw(const PharaohLiveActionButtons *); /* 0x004C5CE0 */
#endif
