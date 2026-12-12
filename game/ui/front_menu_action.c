#include "pharaoh/ui/front_menu_action.h"
#include "pharaoh/ui/menu_mode_ids.h"

#include <stddef.h>

enum {
    FRONT_MENU_ACTION_PLAYER_SELECTION = 0,
    FRONT_MENU_ACTION_SUPPORT = 1,
    FRONT_MENU_ACTION_CUSTOM_MAPS = 2,
    FRONT_MENU_ACTION_HIGH_SCORES = 3,
    FRONT_MENU_ACTION_EXIT = 4,
    FRONT_MENU_HIGH_SCORES_WINDOW = 0x53
};

/* Complete typed logical owner of native callback 0x00417FF0. */
void pharaoh_front_menu_dispatch_action(void *user_data)
{
    PharaohFrontMenuActionContext *const context = user_data;
    PharaohFrontMenuActionState *const state = context->state;
    const PharaohFrontMenuActionOperations *const operations =
        context->operations;
    const int32_t action = state->input_state->selected_primary_parameter;

    *state->action_active = 0;
    *state->menu_action_reset = 1;

    switch (action) {
    case FRONT_MENU_ACTION_PLAYER_SELECTION:
        operations->open_player_selection(operations->user_data);
        *state->continue_campaign_pending = 0;
        break;

    case FRONT_MENU_ACTION_SUPPORT:
        /* SW_MINIMIZE, then the support site with SW_SHOW. */
        (void)operations->show_window(operations->user_data, *state->window, 6);
        (void)operations->shell_execute(operations->user_data, *state->window,
            state->open_operation, state->support_website, NULL, NULL, 5);
        break;

    case FRONT_MENU_ACTION_CUSTOM_MAPS:
        *state->campaign_flow_mode = 2;
        *state->map_selection_returns_to_front_menu = 1;
        *state->save_selection_mode = 0;
        *state->continue_campaign_pending = 0;
        *state->map_selection_campaign_mode = MapSelectionListCustomMaps;
        *state->map_selection_mode = 3;
        operations->open_custom_map_selection(operations->user_data);
        break;

    case FRONT_MENU_ACTION_HIGH_SCORES:
        operations->open_high_scores(operations->user_data);
        *state->current_window_id = FRONT_MENU_HIGH_SCORES_WINDOW;
        break;

    case FRONT_MENU_ACTION_EXIT:
        /* WM_KEYDOWN with VK_ESCAPE. */
        (void)operations->post_message(operations->user_data, *state->window,
            0x100u, 0x1bu, 0);
        break;

    default:
        break;
    }
}

void pharaoh_front_menu_ignore_secondary_action(void *user_data)
{
    (void)user_data;
}

void pharaoh_front_menu_confirm_exit(PharaohFrontMenuExitState *state,
    const PharaohFrontMenuExitOperations *operations)
{
    const char *body;
    const char *title;
    int32_t result;

    operations->stop_video(operations->user_data);
    body = operations->select_body_text(operations->user_data, 5, 0);
    title = operations->select_title_text(operations->user_data, 5, 1);
    result = operations->show_message_box(operations->user_data,
        title, body, 4);
    *state->mouse_button_bits = 0;
    if (result == 6) {
        *state->post_close_requested = 1;
        *state->redraw_request = 1;
    }
}
