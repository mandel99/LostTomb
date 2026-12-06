/* List scrollbar dragging. */
#include "pharaoh/ui/list_slider_drag.h"

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"

int32_t pharaoh_list_slider_drag(const PharaohListSliderDragState *s)
{
    int32_t offset;

    if (*s->item_count < 0x0d || *s->left_down == 0) {
        return 0;
    }
    if (*s->mouse_x < *s->origin_x + 0x1d0 || *s->mouse_x > *s->origin_x + 0x1f0 ||
            *s->mouse_y < *s->origin_y + 0x91 || *s->mouse_y > *s->origin_y + 300) {
        return 0;
    }
    offset = *s->mouse_y - *s->origin_y - 0x91;
    if (offset > 0x82) {
        offset = 0x82;
    }
    *s->scroll = pharaoh_adjust_by_percentage(*s->item_count - 0x0c,
        pharaoh_scale_value_to_percent(offset, 0x82).value);
    *s->redraw_requested = 1;
    return 1;
}
