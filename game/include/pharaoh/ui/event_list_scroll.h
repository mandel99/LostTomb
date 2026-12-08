#ifndef PHARAOH_UI_EVENT_LIST_SCROLL_H
#define PHARAOH_UI_EVENT_LIST_SCROLL_H

#include <stdint.h>

typedef struct PharaohEventListScrollContext {
    int32_t event_count;            /* 0x00785D70 */
    int32_t scroll_position;        /* 0x0078A620 */
    int32_t panel_x;                /* 0x00E38DA8 */
    int32_t panel_y;                /* 0x00E38DA4 */
    int32_t mouse_x, mouse_y;
    uint8_t mouse_left_down;
    uint8_t *redraw_requested;
    int32_t scrollbar_image_base;   /* 0x00F56494 */
    void (*draw_image)(void *user_data, int32_t image_id, int32_t x, int32_t y); /* 0x0053E590 */
    void *user_data;
} PharaohEventListScrollContext;

uint32_t pharaoh_event_list_drag_scrollbar(PharaohEventListScrollContext *context);
void pharaoh_event_list_draw_scroll_dot(const PharaohEventListScrollContext *context);

#endif
