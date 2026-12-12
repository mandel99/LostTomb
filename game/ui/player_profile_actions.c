#include "pharaoh/ui/player_profile_actions.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/runtime/file_extension_operations.h"
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/ui/window_ids.h"

static const char profile_open_mode[] = "rb";              /* 0x005763BC */
static const char campaign_filename[] = "campaign.txt";    /* 0x00578D98 */

void pharaoh_player_profile_open_menu(const PharaohPlayerProfileActions *context)
{
    if (context->player_name[0] == '\0') {
        context->open_popup(context->user_data,
            PHARAOH_PLAYER_MESSAGE_NAME_REQUIRED,
            PHARAOH_PLAYER_POPUP_ACCEPT_NONE, 1);
        return;
    }
    /* The native first calls the empty 0x0051F780. */
    context->show_main_menu(context->user_data);
    *context->redraw = 1;
}

void pharaoh_player_profile_load_clicked(const PharaohPlayerProfileActions *context)
{
    const int32_t count = context->profiles->count;
    int32_t selected;
    uintptr_t name;

    if (*context->clicked_row >= count) return;
    selected = *context->clicked_row + *context->first_visible_profile;
    *context->selected_profile = selected;
    if (selected < 0 || selected >= count) return;
    /* The native tests the string base plus the offset for zero. */
    name = (uintptr_t)context->profiles->offsets[selected] +
        (uintptr_t)context->profiles->strings;
    if (name == 0u) return;
    memset(context->player_name, 0, PHARAOH_PLAYER_NAME_CAPACITY);
    memcpy(context->player_name, (const char *)name,
        strlen((const char *)name) + 1u);
    pharaoh_file_remove_extension(context->player_name);
    (void)context->load_campaign_profile(context->user_data,
        pharaoh_player_record_path(context->record_path,
            context->player_name));
    *context->redraw = 1;
}

void pharaoh_player_profile_open_selection(const PharaohPlayerProfileActions *context)
{
    int32_t selected;

    memset(context->player_name, 0, PHARAOH_PLAYER_NAME_CAPACITY);
    context->load_profiles(context->user_data, context->profile_pattern);
    selected = *context->selected_profile;
    *context->current_window_id = WindowPlayerSelection;
    *context->notice_countdown = 0;
    *context->first_visible_profile = 0;
    *context->clicked_row = selected;
    pharaoh_player_profile_load_clicked(context);
    *context->redraw = 1;
    if (context->profiles->count == 0)
        context->begin_new_family(context->user_data);
}

void pharaoh_player_profile_accept_new(const PharaohPlayerProfileActions *context)
{
    char name[PHARAOH_PLAYER_NAME_CAPACITY];
    void *file;
    int32_t count;

    pharaoh_player_name_trim(context->player_name);
    if (context->player_name[0] == '\0') {
        pharaoh_player_profile_open_selection(context);
        return;
    }
    file = context->open_file(context->user_data,
        pharaoh_player_record_path(context->record_path,
            context->player_name), profile_open_mode);
    if (file != NULL) {
        (void)context->close_file(context->user_data, file);
        context->open_popup(context->user_data,
            PHARAOH_PLAYER_MESSAGE_DUPLICATE_FAMILY,
            PHARAOH_PLAYER_POPUP_ACCEPT_BEGIN_NEW_FAMILY, 1);
        return;
    }
    (void)context->load_campaign(context->user_data, campaign_filename);
    (void)context->save_campaign_profile(context->user_data,
        pharaoh_player_record_path(context->record_path,
            context->player_name));
    (void)context->create_directory(context->user_data,
        pharaoh_player_directory_path(context->directory_path,
            context->player_name), NULL);
    memcpy(name, context->player_name, strlen(context->player_name) + 1u);
    pharaoh_player_profile_open_selection(context);
    /* The native reads the count once and keeps the last matching row. */
    count = context->profiles->count;
    for (int32_t index = 0; index < count; ++index) {
        const char *const entry = context->profiles->strings +
            context->profiles->offsets[index];
        if (strcmp(entry, name) == 0) *context->selected_profile = index;
    }
    memcpy(context->player_name, name, strlen(name) + 1u);
    pharaoh_player_profile_open_selection(context);
    pharaoh_player_profile_open_menu(context);
}
