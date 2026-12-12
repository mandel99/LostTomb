/* City-view focus on the next legion. */
#include "pharaoh/military/legion_focus_cycle.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/military/formation_ids.h"

_Static_assert(sizeof(PharaohNativeLegionRecord) == 0x90, "native legion stride");

void pharaoh_legion_focus_next(PharaohLegionFocusCycleContext *c)
{
    int32_t found = 0;

    if (*c->current_window != WindowCity) {
        return;
    }
    for (int32_t step = 0; step < 6; ++step) {
        const PharaohNativeLegionRecord *l;
        if (++*c->focused_legion > 6) {
            *c->focused_legion = 1;
        }
        l = &c->legions[*c->focused_legion];
        if (l->state == FormationStateInUse && ((const uint8_t *)l)[0x69] == 0 && l->kind != 0 && found == 0) {
            found = *c->focused_legion;
        }
    }
    *c->focused_legion = found;
    if (found > 0) {
        pharaoh_city_view_focus_tile(c->view,
            *c->grid_start + c->legions[found].x + c->legions[found].y * 0xe4,
            c->focus_x, c->focus_y);
        *c->redraw_requested = 1;
    }
}
