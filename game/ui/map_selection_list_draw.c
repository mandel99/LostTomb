/* Map selection list panel. */
#include "pharaoh/ui/map_selection_list_draw.h"
#include "pharaoh/ui/menu_mode_ids.h"

#include <stddef.h>

void pharaoh_map_selection_list_draw(const PharaohMapSelectionListDrawContext *c,
    const PharaohMapSelectionListDrawOperations *o)
{
    const PharaohCustomMapSelectionState *s = c->state;
    const int32_t campaign = s->map_list == MapSelectionListCampaignMissions;
    const int32_t rows = campaign ? 0x0d : 0x0f;
    const int32_t y_shift = campaign ? 0 : -0x20;

    o->inner_panel(o->user_data, *c->origin_x + 0x0f, *c->origin_y + (campaign ? 0xfc : 0xdc) - 0x0f,
        0x10, rows + 1);
    for (int32_t row = 1; row <= rows; ++row) {
        const int32_t index = s->first_visible_file + row - 1;
        const char *name = pharaoh_map_selection_entry_name(s, index);
        int32_t color;

        if (name == NULL) {
            continue;
        }
        color = *c->color_normal;
        if (*c->focus_row == row || (*c->focus_row == 0 && index == s->selected_file)) {
            color = *c->color_selected;
        } else if (pharaoh_map_selection_entry_kind(s, index) == 2) {
            color = *c->color_campaign;
        }
        o->draw_text(o->user_data, name, *c->origin_x + 0x18,
            *c->origin_y + row * 0x10 + 0xec + y_shift, color, 0);
    }
    if (!campaign) {
        return;
    }
    for (int32_t i = 0; i < 2; ++i) {
        static const int32_t texts[2] = { 0x26, 0x27 };
        const int32_t button = rows + i;
        /* Native 0x0041F220 fetches the button table again for each draw. */
        o->draw_border(o->user_data, 0,
            pharaoh_map_selection_buttons(c->layout, s->map_list) + button,
            i == 0 || *c->focus_row == button + 1, 0, 0);
        o->draw_centered(o->user_data, 0x126, texts[i],
            pharaoh_map_selection_buttons(c->layout, s->map_list) + button,
            *c->font, 0, 4, 7);
    }
    if (s->files->count == 0) {
        o->draw_wrapped(o->user_data, 0x126, 0x28, *c->origin_x + 0x18, *c->origin_y + 0xfc,
            0xeb, *c->color_normal, 0);
    }
    o->draw_border(o->user_data, 0, pharaoh_map_selection_toggle_buttons(c->layout),
        *c->toggle_focus != 0, 0x15e, 0x19a);
}
