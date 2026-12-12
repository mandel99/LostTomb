#include "pharaoh/ui/main_menu_open.h"
#include "pharaoh/ui/menu_mode_ids.h"

enum {
    MAIN_MENU_ACTION_CONTINUE = 0,
    MAIN_MENU_ACTION_CAMPAIGN = 1,
    MAIN_MENU_ACTION_LOAD_SAVE = 2,
    MAIN_MENU_ACTION_CUSTOM_MAPS = 3,
    MAIN_MENU_ACTION_CHANGE_PLAYER = 4,
    MAIN_MENU_WINDOW_CAMPAIGN = 0x17,
    MAIN_MENU_WINDOW_PLAYER_SELECTION = 0x2f,
    MAIN_MENU_WINDOW_MAIN = 0x30,
    MAIN_MENU_WINDOW_MAP_SELECTION = 0x3d,
    MAIN_MENU_WINDOW_GAMEPLAY = 1
};

/* Complete typed logical owner of Pharaoh.exe 0x004CB800. */
void pharaoh_main_menu_action_continue(
    const PharaohMainMenuActionContext *context)
{
    PharaohMainMenuActionState *const state = context->state;
    const PharaohMainMenuActionOperations *const operations =
        context->operations;
    operations->stop_sound(operations->user_data);
    if (state->window_state->selected_save_available != 0) {
        *state->selection_flag_605a3c = 0;
        *state->selection_flag_6de515 = 0;
        operations->load_selected_save(operations->user_data,
            context->selected_save_path);
        *state->current_window_id = MAIN_MENU_WINDOW_GAMEPLAY;
    } else {
        *state->main_menu_field_7027ac = 0;
        *state->main_menu_field_7027b0 = 0;
        *state->campaign_mode_6fdc98 = CampaignMenuFamily;
        *state->current_window_id = MAIN_MENU_WINDOW_CAMPAIGN;
    }
    *state->redraw_requested = 1;
}

/* Complete typed logical owner of Pharaoh.exe 0x004CB860. */
void pharaoh_main_menu_action_campaign(
    const PharaohMainMenuActionContext *context)
{
    PharaohMainMenuActionState *const state = context->state;
    const PharaohMainMenuActionOperations *const operations =
        context->operations;
    if (state->window_state->menu_active == 0) return;
    if (operations->has_campaign_history(operations->user_data) == 0 &&
        operations->confirm_campaign_restart(operations->user_data) == 7)
        return;
    if (state->window_state->campaign_period_open != 0) {
        *state->current_window_id = MAIN_MENU_WINDOW_CAMPAIGN;
        *state->campaign_mode_6fdc98 = CampaignMenuExploreHistory;
    } else {
        *state->selection_flag_605a3c = 0;
        *state->selection_flag_6de515 = 0;
        *state->map_mode_704dac = 2;
        *state->map_changed_704db0 = 1;
        /* The map selection opener switches to its window itself. */
        operations->open_map_selection(operations->user_data);
    }
    *state->redraw_requested = 1;
}

/* Complete typed logical owner of Pharaoh.exe 0x004CB910. */
void pharaoh_main_menu_action_load_save(
    const PharaohMainMenuActionContext *context)
{
    PharaohMainMenuActionState *const state = context->state;
    const PharaohMainMenuActionOperations *const operations =
        context->operations;
    if (state->window_state->save_directory_has_files != 0) {
        *state->selection_flag_605a3c = 0;
        *state->selection_flag_6de515 = 0;
        operations->open_saved_game_dialog(operations->user_data);
        *state->load_dialog_return_window = MAIN_MENU_WINDOW_MAIN;
    }
}

/* Complete typed logical owner of Pharaoh.exe 0x004CB940. */
void pharaoh_main_menu_action_custom_maps(
    const PharaohMainMenuActionContext *context)
{
    PharaohMainMenuActionState *const state = context->state;
    const PharaohMainMenuActionOperations *const operations =
        context->operations;
    *state->campaign_mode_e38ebc = 2;
    *state->selection_flag_605a3c = 0;
    *state->selection_flag_6de515 = 0;
    *state->map_changed_704db0 = 0;
    *state->map_mode_704dac = 3;
    /* Tail call: the opener selects its window and requests the redraw. */
    operations->open_map_selection(operations->user_data);
}

void pharaoh_main_menu_dispatch_action(
    const PharaohMainMenuActionContext *context, int32_t action)
{
    PharaohMainMenuActionState *const state = context->state;
    const PharaohMainMenuActionOperations *const operations =
        context->operations;

    switch (action) {
    case MAIN_MENU_ACTION_CONTINUE:
        pharaoh_main_menu_action_continue(context);
        break;
    case MAIN_MENU_ACTION_CAMPAIGN:
        pharaoh_main_menu_action_campaign(context);
        break;
    case MAIN_MENU_ACTION_LOAD_SAVE:
        pharaoh_main_menu_action_load_save(context);
        break;
    case MAIN_MENU_ACTION_CUSTOM_MAPS:
        pharaoh_main_menu_action_custom_maps(context);
        break;

    case MAIN_MENU_ACTION_CHANGE_PLAYER:
        operations->open_player_selection(operations->user_data);
        *state->current_window_id = MAIN_MENU_WINDOW_PLAYER_SELECTION;
        *state->redraw_requested = 1;
        break;

    default:
        break;
    }
}
