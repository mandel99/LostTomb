#ifndef PHARAOH_UI_EVENT_LIST_SCROLL_H
#define PHARAOH_UI_EVENT_LIST_SCROLL_H

#include <stdint.h>

typedef struct PharaohEventListScrollContext {
    int32_t event_count;
    int32_t scroll_position;
    int32_t panel_x, panel_y;
    int32_t mouse_x, mouse_y;
    uint8_t mouse_left_down;
    uint8_t *redraw_requested;
    int32_t scrollbar_image_base;
    void (*draw_image)(void *user_data, int32_t image_id, int32_t x, int32_t y);
    void *user_data;
} PharaohEventListScrollContext;

uint32_t pharaoh_event_list_drag_scrollbar(PharaohEventListScrollContext *context);
void pharaoh_event_list_draw_scroll_dot(const PharaohEventListScrollContext *context);

#endif
