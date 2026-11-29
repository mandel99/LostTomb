#ifndef PHARAOH_UI_MISSION_VIEWS_H
#define PHARAOH_UI_MISSION_VIEWS_H

#include <stdint.h>

typedef struct PharaohMissionViewOperations {
    void (*draw_image_buttons)(void *user_data, int32_t x, int32_t y,
        const void *buttons, int32_t count);
    void (*draw_scrollbar_dot)(void *user_data);
} PharaohMissionViewOperations;

typedef struct PharaohMissionViewContext {
    int32_t ui_panel_x;
    int32_t ui_panel_y;
    int32_t window_ui_redraw;
    int32_t dialog_scroll_max;
    const void *scroll_up_buttons;
    const void *scroll_down_buttons;
    PharaohMissionViewOperations operations;
    void *user_data;
} PharaohMissionViewContext;

void pharaoh_mission_briefing_draw_scroll(PharaohMissionViewContext *context);

#endif
