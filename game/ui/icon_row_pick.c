/* Icon row click selection. */
#include "pharaoh/ui/icon_row_pick.h"

#include <stddef.h>

#include "pharaoh/core/static_objects.h"
#include "pharaoh/runtime/mouse_update.h"

_Static_assert(sizeof(PharaohIconRowRecord) == 0x40 &&
    offsetof(PharaohIconRowRecord, icon_count) == 0x38, "native icon row record");

void pharaoh_icon_row_pick(const PharaohIconRowPickState *s)
{
    const int32_t row = *s->selected_row;
    const PharaohIconRowRecord *r;
    const int32_t *icons;

    if (*s->left_went_up == 0 || row < 0 || row >= *s->row_count) {
        return;
    }
    r = &s->rows[row];
    icons = &r->icons[0][0];
    for (int32_t i = 0; i < r->icon_count; ++i) {
        if (pharaoh_mouse_inside_rect(*s->mouse_x, *s->mouse_y, icons[i * 3] + *s->origin_x,
                icons[i * 3 + 1] + *s->origin_y, 0x2c, 0x2c) != 0) {
            *s->picked = (uint8_t)(i + 1);
            (void)pharaoh_native_return_zero_0047d350();
            *s->redraw_requested = 1;
            return;
        }
    }
}
