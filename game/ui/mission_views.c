#include "pharaoh/ui/mission_views.h"

/* Complete typed rendering translation of Pharaoh.exe 0x00418F70,
 * migrated from the prior LostTomb C owner. */
void pharaoh_mission_briefing_draw_scroll(PharaohMissionViewContext *context)
{
    context->window_ui_redraw = 1;
    if (context->dialog_scroll_max == 0) return;
    context->operations.draw_image_buttons(context->user_data,
        context->ui_panel_x + 554, context->ui_panel_y + 168,
        context->scroll_up_buttons, 1);
    context->operations.draw_image_buttons(context->user_data,
        context->ui_panel_x + 554, context->ui_panel_y + 382,
        context->scroll_down_buttons, 1);
    context->operations.draw_scrollbar_dot(context->user_data);
}

