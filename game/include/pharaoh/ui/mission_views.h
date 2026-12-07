#ifndef PHARAOH_UI_MISSION_VIEWS_H
#define PHARAOH_UI_MISSION_VIEWS_H

#include <stdint.h>

typedef struct PharaohMissionViewOperations {
    /* 0x00425730 */
    void (*draw_image_buttons)(void *user_data, int32_t x, int32_t y,
        const void *buttons, int32_t count);
    void (*draw_scrollbar_dot)(void *user_data); /* 0x004C72B0 */
} PharaohMissionViewOperations;

typedef struct PharaohMissionViewContext {
    int32_t ui_panel_x; /* 0x006FDCA0 */
    int32_t ui_panel_y; /* 0x006FDC9C */
    uint8_t window_ui_redraw; /* 0x00E38DC9 */
    int32_t dialog_scroll_max; /* 0x00D3B134 */
    const void *scroll_up_buttons; /* 0x005C7DF8 */
    const void *scroll_down_buttons; /* 0x005C7E20 */
    PharaohMissionViewOperations operations;
    void *user_data;
} PharaohMissionViewContext;

void pharaoh_mission_briefing_draw_scroll(PharaohMissionViewContext *context);

#endif
