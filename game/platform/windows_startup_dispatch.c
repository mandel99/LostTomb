#include "pharaoh/platform/windows_startup_dispatch.h"
#include "pharaoh/ui/menu_mode_ids.h"
#include "pharaoh/platform/windows_clock.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/platform/windows_advisors.h"
#include "pharaoh/ui/campaign_menu.h"
#include "pharaoh/ui/front_menu_action.h"
#include "pharaoh/ui/main_menu.h"
#include "pharaoh/ui/map_selection_invasions.h"
#include "pharaoh/ui/load_save_dialog.h"
#include "pharaoh/scenario/campaign_continue.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/platform/windows_mission_runtime.h"
#include "pharaoh/platform/windows_city_keys.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_display_mode.h"
#include "pharaoh/platform/windows_timed_window.h"
#include "pharaoh/platform/windows_menu_state.h"
#include "pharaoh/runtime/file_extension_operations.h"
#include "pharaoh/runtime/file_exists_media_fallback.h"
#include "pharaoh/scenario/map_file_exists.h"
#include "pharaoh/ui/file_dialog_confirm.h"
#include "pharaoh/scenario/load_extensions.h"
#include "pharaoh/scenario/campaign_start.h"
#include "pharaoh/ui/mission_speech_screen.h"
#include "pharaoh/runtime/sound_stream_fade.h"
#include "pharaoh/runtime/frame_pixel_effect_live.h"
#include "pharaoh/ui/sidebar_background.h"
#include "pharaoh/assets/sprite_pixel_conversion.h"
#include "pharaoh/ui/menu_system_actions.h"
#include "pharaoh/editor/map_dialog_action.h"
#include "pharaoh/editor/validation.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/core/memory_strings.h"
#include "pharaoh/runtime/game_state_initialization.h"

#include <windowsx.h>
#include <shellapi.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const PharaohMenuRect player_selection_rects[16] = {
    {160,128,448,144}, {160,144,448,160}, {160,160,448,176},
    {160,176,448,192}, {160,192,448,208}, {160,208,448,224},
    {160,224,448,240}, {160,240,448,256}, {160,256,448,272},
    {160,272,448,288}, {160,288,448,304}, {160,304,448,320},
    {142,332,267,357}, {276,332,406,357}, {418,332,498,357},
    {196,362,446,387}
};
static const PharaohMenuRect saved_game_row_rects[12] = {
    {160,128,448,144}, {160,144,448,160}, {160,160,448,176},
    {160,176,448,192}, {160,192,448,208}, {160,208,448,224},
    {160,224,448,240}, {160,240,448,256}, {160,256,448,272},
    {160,272,448,288}, {160,288,448,304}, {160,304,448,320}
};

enum {
    FAMILY_MESSAGE_NONE = 0,
    FAMILY_MESSAGE_DELETE = 1,
    FAMILY_MESSAGE_DUPLICATE = 2
};

static void load_selected_family(PharaohWindowsStartupDispatch *dispatch);
static void player_profile_actions_bind(
    PharaohWindowsStartupDispatch *dispatch,
    PharaohPlayerProfileActions *actions);

/* The profile save writes the campaign and the suffix after it as one block. */
_Static_assert(offsetof(PharaohWindowsStartupHost, campaign_profile_suffix) ==
        offsetof(PharaohWindowsStartupHost, campaign) + sizeof(PharaohCampaign),
    "campaign profile suffix follows the campaign");

static void *profile_file_open(const char *path, const char *mode)
{
    FILE *file = NULL;
    if (fopen_s(&file, path, mode) != 0) return NULL;
    return file;
}

static uint32_t profile_file_read(PharaohCampaignProfileFile *profile,
                                  uint32_t size, uint32_t count, void *file)
{
    return (uint32_t)fread(profile, size, count, (FILE *)file);
}

static int32_t profile_file_seek(void *file, int32_t offset, int32_t origin)
{
    return fseek((FILE *)file, offset, origin);
}

static uint32_t profile_file_write(const void *data, uint32_t size,
                                   uint32_t count, void *file)
{
    return (uint32_t)fwrite(data, size, count, (FILE *)file);
}

static int32_t profile_file_close(void *file)
{
    return fclose((FILE *)file);
}

static const PharaohCampaignProfileFileOps campaign_profile_files = {
    "rb", "wb", profile_file_open, profile_file_read, profile_file_write,
    profile_file_seek, profile_file_close
};

static void map_selection_adjust_difficulty_ui(
    PharaohWindowsStartupDispatch *dispatch, int32_t decrement)
{
    PharaohWindowsStartupHost *const host = dispatch->host;
    int32_t difficulty = host->settings.difficulty + (decrement ? -1 : 1);
    if (difficulty < 0) difficulty = 0;
    else if (difficulty > 4) difficulty = 4;
    host->settings.difficulty = difficulty;
    (void)pharaoh_building_model_load(&host->building_model_context);
    (void)pharaoh_figure_model_load(&host->figure_model_context);
    (void)pharaoh_tax_sentiment_model_load(&host->tax_model_context);
    host->graphics.redraw_requested = 1;
}

static uint32_t frame_clock(void *user_data)
{
    (void)user_data;
    return pharaoh_windows_tick_count_ms();
}

static void present_frame(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    pharaoh_windows_startup_host_present_frame(dispatch->host);
}

/* The hailstorm countdown 0x0078D7A0 that the refresh 0x004D0280 reads is
   the mission scene's cell; it keeps its last value without a mission. */
static void sync_hailstorm_countdown(PharaohWindowsStartupDispatch *dispatch)
{
    const PharaohMissionScene *const scene = dispatch->mission_runtime != NULL ?
        pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime) : NULL;
    const PharaohSavedSceneStorage *const saved =
        scene != NULL ? pharaoh_mission_scene_storage(scene) : NULL;
    const int32_t *const countdown = saved != NULL ?
        pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_SOUND_COUNTDOWN_THIRD, sizeof(int32_t)) : NULL;
    if (countdown != NULL) dispatch->refresh.hailstorm_countdown = *countdown;
}

/* 0x0051E990 from the hailstorm refresh, after the game frame released the
   back buffer: the sidebar is drawn again under a lock of its own, through
   the game frame's drawing context. The city UI's drawing contexts hold the
   pixels of the frame's lock; a lock that returned other pixels would leave
   them stale, so it draws nothing. */
static void refresh_draw_sidebar_background(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohWindowsStartupHost *const host = dispatch->host;
    PharaohImageDrawContext *const image_draw =
        dispatch->mission_runtime != NULL ?
        pharaoh_windows_mission_runtime_image_draw(dispatch->mission_runtime) :
        NULL;
    const PharaohSidebarBackgroundState *sidebar;
    const PharaohSidebarBackgroundOperations *operations;
    uint8_t *pixels;
    int32_t pitch_bytes;
    if (image_draw == NULL ||
        pharaoh_windows_city_ui_sidebar(host, &sidebar, &operations) == 0 ||
        pharaoh_windows_startup_host_begin_game_frame(host, &pixels,
            &pitch_bytes) == 0) {
        return;
    }
    if (pixels == image_draw->surface_pixels &&
        pitch_bytes == image_draw->pitch_bytes) {
        host->game_image_draw = image_draw;
        pharaoh_sidebar_draw_background(sidebar, operations);
    }
    pharaoh_windows_startup_host_end_game_frame(host);
}

/* 0x004D0650 from the refresh's screen fade. The native writes the back
   pixels that 0x004D0480 probed once; here each step locks the frame and
   runs the effect over the fade object with that lock as its back pixels,
   the lock's pitch as its row width, and, behind a 32-bit desktop surface,
   the host's 16-bit frame in the sprite pixel format. The fade keeps the
   step count the effect leaves. Width limit: the sidebar edge 0x00F53F64,
   or 0x00F53F60 while the sidebar 0x00F53F78 is collapsed. */
static void refresh_screen_fade_step(void *user_data, PharaohScreenFade *fade,
    int32_t buffer_index)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohWindowsStartupHost *const host = dispatch->host;
    const PharaohRandomGeneratorContext *const random =
        pharaoh_windows_startup_host_game_random(host);
    const PharaohSidebarBackgroundState *sidebar;
    const PharaohSidebarBackgroundOperations *operations;
    uint8_t *pixels;
    int32_t pitch_bytes;
    if (buffer_index != PHARAOH_SCREEN_FADE_BACK_PIXELS || random == NULL ||
        pharaoh_windows_city_ui_sidebar(host, &sidebar, &operations) == 0 ||
        pharaoh_windows_startup_host_begin_game_frame(host, &pixels,
            &pitch_bytes) == 0) {
        return;
    }
    {
        const PharaohFramePixelEffectContext context = {random,
            sidebar->collapsed_x, sidebar->sidebar_x, sidebar->collapsed};
        PharaohScreenFade frame = *fade;
        frame.pixels[PHARAOH_SCREEN_FADE_BACK_PIXELS] =
            (uint16_t *)(void *)pixels;
        frame.width = pitch_bytes / (int32_t)sizeof(uint16_t);
        frame.height = host->graphics.render_height;
        if (host->game_frame_destination_bits != 16) {
            frame.pixel_format = host->sprite_pixels.pixel_mode ==
                PHARAOH_SPRITE_PIXEL_MODE_RGB565 ?
                PHARAOH_SCREEN_FADE_FORMAT_RGB565 :
                PHARAOH_SCREEN_FADE_FORMAT_RGB555;
        }
        pharaoh_frame_pixel_effect_live(&frame, &context,
            PHARAOH_SCREEN_FADE_BACK_PIXELS);
        fade->steps = frame.steps;
    }
    pharaoh_windows_startup_host_end_game_frame(host);
}

static void clear_video_buffer(void *user_data)
{
    PharaohWindowsStartupHost *const host = user_data;
    (void)pharaoh_graphics_surfaces_clear(&host->graphics,
        &host->graphics_operations);
}

static void window_video_clear(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    clear_video_buffer(dispatch->host);
}

/* 0x00538DC0 from an in-game owner (the victory videos of 0x004EA2C0):
   the window it selects (the video, or the return window when the movie
   cannot open) reaches the host copy the mission frame hands back. */
/* 0x004D8D8D/0x004D8DCE: windows 0x13 and 0x4A give their input to the
   message dialog controls while its video flag is set. */
static void video_dialog_input(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    if (pharaoh_windows_mission_runtime_message_video_input(dispatch->mission_runtime,
            dispatch->input.mouse_x, dispatch->input.mouse_y) != 0)
        dispatch->refresh.current_window_id = dispatch->host->current_window_id;
}

static int32_t window_video_start(void *user_data, const char *path,
    int32_t x, int32_t y, int32_t flags, int32_t return_window)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const int32_t started = pharaoh_smacker_window_video_start(&dispatch->video,
        path, x, y, flags, return_window, &dispatch->movie_open);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
    return started;
}

static int32_t map_selection_load_custom_preview(void *user_data,
    const char *path, int32_t mode)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    int32_t result;
    (void)mode;
    result = pharaoh_scenario_preview_load_map(
        &dispatch->custom_map_selection.preview, path);
    if (result == 0) {
        dispatch->custom_map_selection.preview_invasion_count =
            pharaoh_map_selection_count_invasions(
                (PharaohMapSelectionEventList *)(void *)
                    dispatch->custom_map_selection.preview.events,
                &dispatch->custom_map_selection.preview_current_event,
                &dispatch->custom_map_selection.preview_invasion_search);
    }
    return result;
}

static int32_t map_selection_load_campaign_preview(void *user_data,
    int32_t package_index, int32_t skip_initialize)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    int32_t result;
    (void)skip_initialize;
    if (package_index != 0) return 0;
    /* 0x0041F721: the row's mission stays in the settings byte 0x00E38EA8,
       which the start 0x0041F5C0 and the briefing load read. */
    dispatch->host->settings.mission_id =
        dispatch->custom_map_selection.warning_text_id;
    result = pharaoh_scenario_preview_load_campaign_mission(
        &dispatch->custom_map_selection.preview, "mission1.pak",
        dispatch->custom_map_selection.warning_text_id);
    if (result != 0) {
        dispatch->custom_map_selection.preview_invasion_count =
            pharaoh_map_selection_count_invasions(
                (PharaohMapSelectionEventList *)(void *)
                    dispatch->custom_map_selection.preview.events,
                &dispatch->custom_map_selection.preview_current_event,
                &dispatch->custom_map_selection.preview_invasion_search);
    }
    return result;
}

static void map_selection_activate_row(
    PharaohWindowsStartupDispatch *dispatch, int32_t visible_row)
{
    const PharaohMapSelectionOperations operations = {
        dispatch,
        map_selection_load_custom_preview,
        map_selection_load_campaign_preview,
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
    };
    pharaoh_map_selection_activate(&dispatch->custom_map_selection,
        visible_row, &operations,
        &dispatch->host->graphics.redraw_requested);
}

/* Native 0x00516BB0, through its C translation. */
static void front_menu_open_player_selection(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohPlayerProfileActions actions;

    player_profile_actions_bind(dispatch, &actions);
    pharaoh_player_profile_open_selection(&actions);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

static int32_t front_menu_show_window(void *user_data, void *window,
                                      int32_t command)
{
    (void)user_data;
    return ShowWindow((HWND)window, command);
}

static uintptr_t front_menu_shell_execute(void *user_data, void *window,
    const char *operation, const char *filename, const char *parameters,
    const char *directory, int32_t show)
{
    (void)user_data;
    return (uintptr_t)ShellExecuteA((HWND)window, operation, filename,
        parameters, directory, show);
}

/* Native 0x0041F870 for every caller (the front menu 0x00417FF0, the main
   menu 0x004CB860, 0x00418640): the caller has set the mode 0x00704DB0. */
static void map_selection_show(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohCustomMapSelectionState *const state =
        &dispatch->custom_map_selection;
    const PharaohMapSelectionOperations operations = {
        dispatch,
        map_selection_load_custom_preview,
        map_selection_load_campaign_preview,
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
    };
    /* The host's list helpers keep the rows the native draw derives from
       the mode (13 campaign rows, 15 custom-map rows). */
    state->visible_rows =
        state->map_list == MapSelectionListCampaignMissions ? 13 : 15;
    pharaoh_map_selection_show(state, &dispatch->host->campaign,
        &operations, &dispatch->refresh.current_window_id,
        &dispatch->host->graphics.redraw_requested,
        &dispatch->host->button_parameter);
    dispatch->host->current_window_id = WindowMapSelection;
    dispatch->map_selection_focused_button = 0;
    dispatch->map_selection_hovered_row = -1;
}

static void front_menu_open_custom_maps(void *user_data)
{
    map_selection_show(user_data);
}

static void front_menu_open_high_scores(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    (void)pharaoh_high_scores_load(&dispatch->high_scores,
        &dispatch->high_scores_operations, "save\\highscore.jas");
    dispatch->host->graphics.redraw_requested = 1;
}

static int32_t front_menu_post_message(void *user_data, void *window,
    uint32_t message, uintptr_t wparam, intptr_t lparam)
{
    (void)user_data;
    return PostMessageA((HWND)window, message, (WPARAM)wparam,
        (LPARAM)lparam);
}

static void exit_box_stop_video(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    if (dispatch->transition.video->playback_active != 0) {
        pharaoh_smacker_window_video_stop(dispatch->transition.video,
            &dispatch->movie_stop);
    }
}

static const char *exit_box_select_text(void *user_data, int32_t group,
    int32_t entry)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    pharaoh_text_select(&dispatch->host->text_selection, group, entry);
    return dispatch->host->text_selection.current;
}

static int32_t exit_box_has_message(void *user_data)
{
    MSG message;
    (void)user_data;
    return PeekMessageA(&message, NULL, 0, 0, PM_NOREMOVE) != 0;
}

static int32_t exit_box_get_dispatch_message(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    MSG message;
    const int message_result = GetMessageA(&message, NULL, 0, 0);
    if (message_result <= 0) {
        /* The nested confirmation loop consumed WM_QUIT.  Hand it back to
           WinMain's loop; otherwise the destroyed window leaves audio alive. */
        if (message_result == 0) {
            PostQuitMessage((int)message.wParam);
        }
        dispatch->host->shutdown_requested = 1;
        return 0;
    }
    (void)TranslateMessage(&message);
    (void)DispatchMessageA(&message);
    return 1;
}

static void exit_box_wait_message(void *user_data)
{
    (void)user_data;
    (void)WaitMessage();
}

/* Diagnostic-only: the scripted mouse is advanced by the game input update,
   which the nested modal loop of 0x00538CD0 never runs, so a scripted press
   could never reach the box's buttons. Take the same edges here that the
   dispatch frame takes from the native cells the script writes. Real input
   arrives as Win32 messages the modal loop dispatches, and is untouched. */
static void diagnostic_pump_modal_input(
    PharaohWindowsStartupDispatch *dispatch)
{
    const PharaohMouseUpdateState *mouse;
    if (pharaoh_windows_game_input_diagnostic_mouse_active() == 0) return;
    if (pharaoh_windows_game_input_update(&dispatch->game_input,
            dispatch->host) != PHARAOH_MOUSE_UPDATE_COMPLETE) {
        return;
    }
    mouse = &dispatch->game_input.mouse;
    dispatch->input.mouse_x = mouse->logical_x;
    dispatch->input.mouse_y = mouse->logical_y;
    if (mouse->left_button_pressed != 0) {
        dispatch->left_press_active = 1;
        dispatch->left_press_window = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 1;
    }
    if (mouse->left_button_released != 0) {
        if (dispatch->left_press_active != 0) {
            dispatch->input.mouse_left_went_up = 1;
        }
        dispatch->left_press_active = 0;
    }
}

static int32_t exit_box_run_frame(void *user_data, const char *title,
    const char *body, uint32_t type)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohMessageBoxState *const box = &dispatch->exit_message_box;
    PharaohMenuRect button_rects[PHARAOH_MESSAGE_BOX_MAX_BUTTONS];
    PharaohGenericButtonFocusState focus_state = { 0 };
    int32_t index;

    diagnostic_pump_modal_input(dispatch);
    box->focused_button = 0;
    (void)pharaoh_windows_startup_host_draw_message_box(dispatch->host, box,
        title, body, type);
    for (index = 0; index < box->button_count; ++index) {
        button_rects[index].left = box->buttons[index].left;
        button_rects[index].top = box->buttons[index].top;
        button_rects[index].right = box->buttons[index].right;
        button_rects[index].bottom = box->buttons[index].bottom;
    }
    box->focused_button = pharaoh_generic_rects_get_focus(
        0, 0, button_rects, box->button_count, dispatch->input.mouse_x,
        dispatch->input.mouse_y, &focus_state);
    if (box->focused_button != 0 &&
        dispatch->left_pressed_this_frame != 0 &&
        dispatch->left_press_window == 0x54) {
        pharaoh_message_box_select(box, box->focused_button - 1);
    }
    dispatch->left_pressed_this_frame = 0;
    dispatch->input.mouse_left_went_up = 0;
    dispatch->input.mouse_right_went_up = 0;
    (void)pharaoh_windows_startup_host_draw_message_box(dispatch->host, box,
        title, body, type);
    pharaoh_windows_startup_host_present_frame(dispatch->host);
    return box->activated != 0 ?
        box->buttons[box->selected_index].result : -1;
}

static void exit_box_post_close(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    (void)PostMessageA((HWND)dispatch->host->window_startup.window.window,
        WM_CLOSE, 0, 0);
}

static int32_t front_menu_show_exit_box(void *user_data, const char *title,
    const char *body, uint32_t type)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohMessageBoxState *const box = &dispatch->exit_message_box;
    PharaohMessageBoxModalState state;
    const PharaohMessageBoxModalOperations operations = {
        dispatch, exit_box_has_message, exit_box_get_dispatch_message,
        exit_box_wait_message, exit_box_run_frame, exit_box_post_close
    };
    int32_t result;

    memset(box, 0, sizeof(*box));
    box->screen_width = dispatch->host->graphics.render_width;
    box->screen_height = dispatch->host->graphics.render_height;
    /* These variants are also the menu's measured/normal/large draw fonts. */
    box->title_font = 640;
    box->body_font = 635;
    box->title_draw_font = 641;
    state.box = box;
    state.current_window_id = &dispatch->refresh.current_window_id;
    state.redraw_request = &dispatch->host->graphics.redraw_requested;
    state.post_close_requested = &dispatch->exit_post_close_requested;
    state.display_unavailable = &dispatch->message_box_display_unavailable;
    state.display_ready = &dispatch->message_box_display_ready;
    dispatch->exit_message_box_active = 1;
    dispatch->message_box_display_unavailable = 0;
    dispatch->message_box_display_ready = 1;
    dispatch->host->current_window_id = 0x54;
    result = pharaoh_message_box_show(&state, &operations, title, body, type);
    dispatch->exit_message_box_active = 0;
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
    return result;
}

static void front_menu_confirm_exit(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohFrontMenuExitState state = {
        &dispatch->mouse_button_state,
        &dispatch->exit_post_close_requested,
        &dispatch->host->graphics.redraw_requested
    };
    const PharaohFrontMenuExitOperations operations = {
        dispatch, exit_box_stop_video, exit_box_select_text,
        exit_box_select_text, front_menu_show_exit_box
    };
    pharaoh_front_menu_confirm_exit(&state, &operations);
    if (dispatch->exit_post_close_requested != 0) {
        dispatch->exit_post_close_requested = 0;
        (void)PostMessageA((HWND)dispatch->host->window_startup.window.window,
            WM_CLOSE, 0, 0);
    }
    dispatch->left_press_active = 0;
    dispatch->right_press_active = 0;
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

static PharaohReadOnlyFile *main_menu_open_file(void *user_data,
    const char *filename, const char *mode)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    (void)mode;
    return dispatch->host->files.operations->open(
        dispatch->host->files.user_data, filename);
}

static int32_t main_menu_close_file(void *user_data,
    PharaohReadOnlyFile *file)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    dispatch->host->files.operations->close(
        dispatch->host->files.user_data, file);
    return 1;
}

static int32_t main_menu_count_matching_files(void *user_data,
    const char *pattern, int32_t search_mode)
{
    PharaohFileList files;
    int32_t count;
    (void)user_data;
    pharaoh_file_list_initialize(&files);
    /* 0x004CB6A0 tests the list count (object +8), not the load result. */
    (void)pharaoh_file_list_load(&files, pattern, (uint8_t)search_mode);
    count = files.count;
    pharaoh_file_list_destroy(&files);
    return count;
}

static void open_selected_player_menu(
    PharaohWindowsStartupDispatch *dispatch)
{
    const PharaohMainMenuOpenOperations operations = {
        dispatch,
        main_menu_open_file,
        main_menu_close_file,
        main_menu_count_matching_files
    };
    const PharaohMainMenuOpenContext context = {
        &dispatch->host->campaign.index,
        &dispatch->main_menu_window,
        dispatch->host->campaign.saved_game_path,
        dispatch->player_selection.player_name,
        &operations
    };

    pharaoh_main_menu_window_show(&context);
    dispatch->refresh.current_window_id =
        dispatch->main_menu_window.active_window;
    dispatch->host->current_window_id =
        dispatch->main_menu_window.active_window;
}

static void show_family_message(PharaohWindowsStartupDispatch *dispatch,
    int32_t first_text_entry, uint8_t native_button_count, uint8_t action)
{
    dispatch->family_message_previous_window =
        dispatch->refresh.current_window_id;
    dispatch->family_message_text_entry = first_text_entry;
    dispatch->family_message_button_count = native_button_count;
    dispatch->family_message_action = action;
    dispatch->family_message_focused_button = 0;
    dispatch->family_message_previous_profile =
        dispatch->player_selection.selected_profile;
    dispatch->refresh.current_window_id = WindowPopup;
    dispatch->host->current_window_id = WindowPopup;
    dispatch->host->graphics.redraw_requested = 1;
}

static void load_selected_family(PharaohWindowsStartupDispatch *dispatch)
{
    char directory[MAX_PATH];
    char profile[MAX_PATH];
    if (pharaoh_player_profile_paths(
            dispatch->player_selection.player_name,
            directory, sizeof(directory), profile, sizeof(profile)) != 0) {
        (void)pharaoh_campaign_profile_load(&dispatch->host->campaign,
            &campaign_profile_files,
            dispatch->host->campaign_profile_suffix, profile);
    }
}

static void reload_family_registry(PharaohWindowsStartupDispatch *dispatch,
    int32_t previous_profile)
{
    (void)pharaoh_player_selection_load_profiles(
        &dispatch->player_selection, previous_profile);
    if (dispatch->player_selection.selected_profile >= 0) {
        load_selected_family(dispatch);
    }
    dispatch->refresh.current_window_id = WindowPlayerSelection;
    dispatch->host->current_window_id = WindowPlayerSelection;
    dispatch->host->graphics.redraw_requested = 1;
    dispatch->player_selection_focused_button = 0;
}

/* Native 0x00516C10: the new-family editor with text field 1 bound to the
   31-byte player-name buffer. */
static void begin_new_family(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohTextInputState *const input = &dispatch->host->text_input;

    memset(dispatch->player_selection.player_name, 0,
        PHARAOH_PLAYER_NAME_CAPACITY);
    dispatch->refresh.current_window_id = WindowNameInput;
    dispatch->host->current_window_id = WindowNameInput;
    input->text_buffers[1] = dispatch->player_selection.player_name;
    input->max_lengths[1] = 0x1f;
    *input->return_pressed = 0;
    pharaoh_text_input_activate(input, 1);
    pharaoh_keyboard_home(input);
    pharaoh_keyboard_end(input);
    dispatch->player_selection_return_window = WindowPlayerSelection;
    dispatch->host->graphics.redraw_requested = 1;
    dispatch->player_selection_focused_button = 0;
}

static void profile_load_list(void *user_data, const char *pattern)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    pharaoh_player_selection_load_profile_list(&dispatch->player_selection,
        pattern);
}

static void profile_begin_new_family(void *user_data)
{
    begin_new_family(user_data);
}

static void profile_open_popup(void *user_data, int32_t message,
    PharaohPlayerPopupAccept accept, int32_t button_count)
{
    show_family_message(user_data, message, (uint8_t)button_count,
        accept == PHARAOH_PLAYER_POPUP_ACCEPT_BEGIN_NEW_FAMILY ?
            FAMILY_MESSAGE_DUPLICATE : FAMILY_MESSAGE_NONE);
}

static void profile_show_main_menu(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    open_selected_player_menu(dispatch);
    dispatch->player_selection_focused_button = 0;
}

static int32_t profile_load_campaign(void *user_data, const char *filename)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    return pharaoh_campaign_load(&dispatch->host->campaign, filename,
        &dispatch->host->campaign_file_operations);
}

static int32_t profile_load_campaign_profile(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    return pharaoh_campaign_profile_load(&dispatch->host->campaign,
        &campaign_profile_files, dispatch->host->campaign_profile_suffix,
        path);
}

static int32_t profile_save_campaign_profile(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    return pharaoh_campaign_profile_save(&dispatch->host->campaign,
        &campaign_profile_files, path);
}

static void *profile_open_file(void *user_data, const char *path,
    const char *mode)
{
    FILE *file = NULL;
    (void)user_data;
    return fopen_s(&file, path, mode) == 0 ? file : NULL;
}

static int32_t profile_close_file(void *user_data, void *file)
{
    (void)user_data;
    return fclose(file);
}

static int32_t profile_create_directory(void *user_data, const char *path,
    void *security)
{
    (void)user_data;
    return CreateDirectoryA(path, security) != 0;
}

static void player_profile_actions_bind(
    PharaohWindowsStartupDispatch *dispatch,
    PharaohPlayerProfileActions *actions)
{
    static const char profile_pattern[] = "Save\\*.dat";
    PharaohPlayerSelectionState *const selection =
        &dispatch->player_selection;

    actions->player_name = selection->player_name;
    actions->profiles = selection->profiles;
    actions->first_visible_profile = &selection->first_visible_profile;
    actions->selected_profile = &selection->selected_profile;
    actions->clicked_row = &dispatch->player_clicked_row;
    actions->current_window_id = &dispatch->refresh.current_window_id;
    actions->notice_countdown = (uint8_t *)&dispatch->ui_feedback_countdown;
    actions->redraw = &dispatch->host->graphics.redraw_requested;
    actions->profile_pattern = profile_pattern;
    actions->record_path = dispatch->player_record_path;
    actions->directory_path = dispatch->player_directory_path;
    actions->user_data = dispatch;
    actions->load_profiles = profile_load_list;
    actions->begin_new_family = profile_begin_new_family;
    actions->open_popup = profile_open_popup;
    actions->show_main_menu = profile_show_main_menu;
    actions->load_campaign = profile_load_campaign;
    actions->load_campaign_profile = profile_load_campaign_profile;
    actions->save_campaign_profile = profile_save_campaign_profile;
    actions->open_file = profile_open_file;
    actions->close_file = profile_close_file;
    actions->create_directory = profile_create_directory;
}

/* Native 0x00516C80, through its C translation. */
static void accept_new_family(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohPlayerProfileActions actions;

    player_profile_actions_bind(dispatch, &actions);
    pharaoh_player_profile_accept_new(&actions);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

static int32_t family_delete_file(void *user_data, const char *path)
{
    (void)user_data;
    return DeleteFileA(path) != 0;
}

static int32_t family_remove_directory(void *user_data, const char *path)
{
    (void)user_data;
    return RemoveDirectoryA(path) != 0;
}

static void family_reload_after_delete(void *user_data,
    int32_t previous)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    reload_family_registry(dispatch, previous);
    if (dispatch->player_selection.profiles->count == 0)
        begin_new_family(dispatch);
}

static void delete_selected_family(PharaohWindowsStartupDispatch *dispatch)
{
    const PharaohPlayerDeleteOperations operations = {
        dispatch, family_delete_file, family_remove_directory,
        family_reload_after_delete
    };
    pharaoh_player_selection_confirm_delete(&dispatch->player_selection,
        1, &operations);
}

static void main_menu_stop_sound(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    pharaoh_digital_sound_stream_close(&dispatch->host->sound.state, 0,
        &dispatch->host->sound.stream_operations);
}

static int32_t main_menu_has_campaign_history(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    return pharaoh_campaign_any_mission_played(
        &dispatch->host->campaign.index);
}

static int32_t main_menu_confirm_campaign_restart(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const char *const title = exit_box_select_text(dispatch, 5, 141);
    const char *const body = exit_box_select_text(dispatch, 5, 142);
    return front_menu_show_exit_box(dispatch, title, body, 4);
}

static void main_menu_open_map_selection(void *user_data)
{
    map_selection_show(user_data);
}

static void map_selection_back(PharaohWindowsStartupDispatch *dispatch)
{
    const PharaohMapSelectionBackOperations operations = {
        dispatch, open_selected_player_menu
    };
    pharaoh_map_selection_back(*dispatch->menu_selection_flag_605a3c,
        &dispatch->refresh.current_window_id,
        &dispatch->host->graphics.redraw_requested, &operations);
    dispatch->host->current_window_id =
        dispatch->refresh.current_window_id;
}

static int32_t campaign_menu_play_video(void *player, const char *path,
                                        int32_t x, int32_t y)
{
    PharaohWindowsStartupDispatch *const dispatch = player;
    PharaohWindowsStartupHost *const host = dispatch->host;
    int32_t played;

    host->current_window_id = dispatch->refresh.current_window_id;
    played = pharaoh_windows_startup_host_play_movie(host, path, x, y);
    dispatch->refresh.current_window_id = host->current_window_id;
    return played;
}

static void campaign_menu_start_campaign(void *user_data, uint32_t period)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohCampaignStartContext context =
        dispatch->host->settings_context.campaign;
    context.settings = &dispatch->host->settings;
    /* 0x00417DD0 takes the period as a signed byte. */
    pharaoh_settings_start_campaign(&context, (int8_t)period);
}

static void campaign_menu_begin_briefing(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const PharaohTimedWindowTransitionStartContext transition = {
        &dispatch->timed_transition,
        pharaoh_windows_timed_window_value(),
        &dispatch->timed_transition_next_window
    };
    const PharaohCampaignBriefingContext context = {
        &dispatch->host->campaign_index,
        &dispatch->host->settings,
        (uint32_t)dispatch->host->settings.is_custom_scenario,
        transition,
        &dispatch->briefing
    };
    /* File row 2 reaches this from inside the mission frame, whose city UI
       still holds the scene. Release the runtime at the next frame instead. */
    dispatch->mission_runtime_release_pending = 1;
    pharaoh_campaign_begin_briefing(&context);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

/* 0x007027B4: the loaded scene's cell while a mission scene exists, else
   the host's copy that the next scene starts from. */
static uint8_t *game_is_replay_cell(PharaohWindowsStartupDispatch *dispatch)
{
    uint8_t *const scene_replay =
        pharaoh_windows_mission_runtime_replay_cell(dispatch->mission_runtime);
    return scene_replay != NULL ? scene_replay : &dispatch->host->game_is_replay;
}

/* ---- Map selection start 0x0041F5C0 ---------------------------------- */
static void map_selection_close_sound(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    /* 0x0041F5CD: stream close 0x0055F561 of channel 0. */
    pharaoh_digital_sound_stream_close(&dispatch->host->sound.state, 0u,
        &dispatch->host->sound.stream_operations);
}

static void map_selection_prepare_start(void *user_data, int32_t value)
{
    /* 0x0051F780 is a bare return. */
    (void)user_data;
    (void)value;
}

static void map_selection_load_selected(void *user_data, const char *name,
    int32_t campaign_kind)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohWindowsStartupHost *const host = dispatch->host;
    (void)strncpy_s(host->scenario_name, sizeof host->scenario_name, name,
        _TRUNCATE);
    /* A campaign row loads again in the briefing's first frame 0x0041A180,
       which runs in the scene the briefing creates. */
    if (campaign_kind != 0) return;
    if (dispatch->mission_runtime == NULL) {
        dispatch->mission_runtime = pharaoh_windows_mission_runtime_create(
            host, &dispatch->briefing, &dispatch->refresh.current_window_id);
    }
    if (dispatch->mission_runtime == NULL) {
        pharaoh_windows_diagnostic_log(
            "LostTomb: custom map start has no mission scene\n");
        return;
    }
    pharaoh_windows_mission_runtime_start_custom_map(dispatch->mission_runtime,
        name, campaign_kind);
}

static void map_selection_start(PharaohWindowsStartupDispatch *dispatch)
{
    uint8_t transition_mode = 0;
    const PharaohMapSelectionOperations operations = {
        dispatch, map_selection_load_custom_preview,
        map_selection_load_campaign_preview, map_selection_close_sound,
        map_selection_prepare_start, map_selection_load_selected,
        campaign_menu_begin_briefing, NULL, NULL, NULL, NULL, NULL
    };
    const PharaohMapSelectionStartState state = {
        game_is_replay_cell(dispatch),
        &dispatch->refresh.current_window_id, &transition_mode,
        &dispatch->host->graphics.redraw_requested
    };
    pharaoh_map_selection_start(&dispatch->custom_map_selection, &operations,
        &state);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

static PharaohCampaignMenuState campaign_menu_state(
    PharaohWindowsStartupDispatch *dispatch)
{
    PharaohCampaignMenuState state = {
        &dispatch->refresh.current_window_id,
        &dispatch->host->graphics.redraw_requested,
        &dispatch->menu_field_7027ac,
        &dispatch->menu_field_7027b0,
        &dispatch->menu_campaign_mode_6fdc98,
        (uint32_t *)(void *)&dispatch->custom_map_selection.map_list,
        dispatch->menu_selection_flag_605a3c,
        &dispatch->menu_selection_flag_6de515,
        &dispatch->menu_map_mode_704dac,
        &dispatch->campaign_started,
        &dispatch->host->settings.mission_id,
        game_is_replay_cell(dispatch),
        (uint32_t *)(void *)&dispatch->host->settings.is_custom_scenario,
        &dispatch->host->settings.cpu,
        &dispatch->host->graphics.screen_width,
        &dispatch->host->graphics.screen_height,
        &dispatch->campaign_intro_player,
        pharaoh_campaign_period_movies
    };
    dispatch->campaign_intro_player = dispatch;
    return state;
}

static void main_menu_open_saved_game_dialog(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    /* The main-menu row 0x004CB910 calls the same dialog entry the File rows
       use, 0x00402450, which carries ebx = 1: load mode in 0x00D3B1C0 and
       return window 1 in 0x00D3B1BC. The caller then overwrites the return
       window with 0x30, so only the mode is set here. */
    dispatch->saved_game_first_visible = 0;
    dispatch->saved_game_selected_row = -1;
    pharaoh_windows_startup_dispatch_open_file_dialog(dispatch, 1);
}

static void map_dialog_open_load(PharaohWindowsStartupDispatch *dispatch);
static void map_dialog_validate_and_open_save(PharaohWindowsStartupDispatch *dispatch);

void pharaoh_windows_startup_dispatch_open_file_dialog(
    PharaohWindowsStartupDispatch *dispatch, int32_t mode)
{
    if (mode == FileDialogOpenMapLoad || mode == FileDialogOpenMapSave) {
        if (mode == FileDialogOpenMapLoad) map_dialog_open_load(dispatch);
        else map_dialog_validate_and_open_save(dispatch);
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        return;
    }
    /* 0x00402450 clears the native 0x006059E8 tool cell; the mission runtime
       owns it while a game is loaded. */
    int32_t *const tool =
        pharaoh_windows_mission_runtime_tool_cell(dispatch->mission_runtime);
    dispatch->load_save.load_latch = (uint32_t *)(void *)(tool != NULL ?
        tool : (int32_t *)(void *)&dispatch->file_dialog_tool_fallback);
    switch (mode) {
    case 1: pharaoh_load_save_enter_load(&dispatch->load_save); break;
    case 2: pharaoh_load_save_enter_delete(&dispatch->load_save); break;
    default: pharaoh_load_save_enter_save(&dispatch->load_save); break;
    }
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
    /* The dialog's OK 0x00402720 is hosted; its save 0x004D4E20 and load
       0x004D5100 file owners are not, and each reports once. */
    pharaoh_windows_diagnostic_log("LostTomb: saved-game dialog opened\n");
}

static void open_file_dialog_hook(void *user_data, int32_t mode)
{
    pharaoh_windows_startup_dispatch_open_file_dialog(user_data, mode);
}

/* 0x004D5100 over the loaded scene. A load from the main menu comes before
   any mission, so the scene is created first, as a custom map start does. */
static void replay_load_saved_game(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    if (dispatch->mission_runtime == NULL)
        dispatch->mission_runtime = pharaoh_windows_mission_runtime_create(
            dispatch->host, &dispatch->briefing,
            &dispatch->refresh.current_window_id);
    if (dispatch->mission_runtime != NULL) {
        (void)pharaoh_windows_mission_runtime_load_file(
            dispatch->mission_runtime, path);
        return;
    }
    if (dispatch->replay_load_reported != 0) return;
    dispatch->replay_load_reported = 1;
    pharaoh_windows_diagnostic_log(
        "LostTomb: saved-game load has no loaded scene\n");
}

static void replay_load_custom_map(void *user_data, const char *filename,
    int32_t mode)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    /* 0x00418618: CALL 0x005405B0(0x00E37078, 0). */
    pharaoh_windows_mission_runtime_start_custom_map(dispatch->mission_runtime,
        filename, mode);
}

/* ---- Window 13 OK 0x00402720 -----------------------------------------
   The pinned image-button table 0x005C79F0 holds four records: cancel at
   (344,335) with parameter 0, accept at (392,335) with parameter 1, both
   calling 0x00402720, and the two scroll arrows calling 0x00402980. The
   confirm is also reached when the name field reports Return, which is what
   0x004D8310 does with the shared 0x00E20998 cell. */
/* Pharaoh.exe 0x005C79F0, the four 0x24-byte records of window 13. */
static const uint32_t native_file_dialog_buttons[36] = {
    0x014f0158,0x00220022,0x016d0004,0x00000004,0x00402720,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x014f0188,0x00220022,0x016d0004,0x00000000,0x00402720,0x0051f780,0x00000001,0x00000001,0x00000000,
    0x007801d0,0x00220022,0x016d0004,0x00000008,0x00402980,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x012c01d0,0x00220022,0x016d0004,0x0000000c,0x00402980,0x0051f780,0x00000001,0x00000001,0x00000000,
};

static void file_dialog_confirm(PharaohWindowsStartupDispatch *dispatch,
    int32_t parameter);

/* The callbacks of 0x005C79F0 with the record parameter 0x00D3B198; the right
   callback 0x0051F780 is the empty native RET. */
static void file_dialog_button_action(void *user_data, uint32_t action)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const int32_t parameter =
        (int32_t)dispatch->file_dialog_button_input.primary_parameter;
    dispatch->host->button_parameter = parameter;
    if (action == UINT32_C(0x00402720)) {
        file_dialog_confirm(dispatch, parameter);
    } else if (action == UINT32_C(0x00402980)) {
        pharaoh_windows_startup_dispatch_scroll_file_list(dispatch, parameter);
    }
}

void pharaoh_windows_startup_dispatch_scroll_file_list(
    PharaohWindowsStartupDispatch *dispatch, int32_t direction)
{
    if (pharaoh_load_dialog_scroll(direction, dispatch->saved_game_files.count,
            &dispatch->saved_game_first_visible,
            &dispatch->saved_game_error_countdown) != 0) {
        dispatch->host->graphics.redraw_requested = 1;
    }
}

void pharaoh_windows_startup_dispatch_scroll_map_list(
    PharaohWindowsStartupDispatch *dispatch, int32_t direction)
{
    if (pharaoh_custom_map_selection_scroll(&dispatch->custom_map_selection,
            direction) != 0) {
        dispatch->host->graphics.redraw_requested = 1;
    }
}

void pharaoh_windows_startup_dispatch_scroll_player_list(
    PharaohWindowsStartupDispatch *dispatch, int32_t direction)
{
    pharaoh_player_selection_scroll(&dispatch->player_selection, direction);
}

static void confirm_remove_extension(void *user_data, char *name)
{
    (void)user_data;
    pharaoh_file_remove_extension(name);
}

static void confirm_append_extension(void *user_data, char *name)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    pharaoh_file_append_extension(&dispatch->host->file_path, name);
}

static const char *confirm_player_directory(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    return pharaoh_player_directory_path(dispatch->file_dialog_directory,
        dispatch->player_selection.player_name);
}

static int32_t confirm_file_exists(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const PharaohFileExistsMediaFallbackContext files = {
        &dispatch->host->file_size, &dispatch->host->media_root,
        &dispatch->host->directory_reset
    };
    return pharaoh_file_exists_with_media_fallback(&files, path);
}

static void confirm_close_sound(void *user_data, int32_t channel)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    pharaoh_digital_sound_stream_close(&dispatch->host->sound.state,
        (uint32_t)channel, &dispatch->host->sound.stream_operations);
}

static void confirm_delete_save(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const PharaohSaveDeleteLive live = {
        &dispatch->host->crt_error, &dispatch->file_selector,
        dispatch->file_dialog_directory,
        dispatch->player_selection.player_name, "\\*.sav"
    };
    (void)pharaoh_save_delete_refresh(&live, path);
}

/* fopen 0x00561A0A: the open file, or NULL. */
static void *confirm_open_file(void *user_data, const char *path,
                               const char *mode)
{
    FILE *handle = NULL;
    (void)user_data;
    if (fopen_s(&handle, path, mode) != 0) return NULL;
    return handle;
}

/* fclose 0x00561994. */
static int32_t confirm_close_file(void *user_data, void *file)
{
    (void)user_data;
    return fclose((FILE *)file);
}

static void confirm_select_text(void *user_data, int32_t group, int32_t entry)
{
    (void)exit_box_select_text(user_data, group, entry);
}

static void confirm_select_text_secondary(void *user_data, int32_t group,
    int32_t entry)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    dispatch->file_dialog_secondary_text =
        exit_box_select_text(user_data, group, entry);
}

static int32_t confirm_message_box(void *user_data, const char *title,
    const char *body, uint32_t type)
{
    return front_menu_show_exit_box(user_data, title, body, type);
}

/* ---- The editor's map file dialog, window 16 -------------------------
   0x00409580 (Load map) and 0x00409830 (Save map, after its validation)
   open it over the list cells of window 13; its OK is 0x004099B0. */
/* Pharaoh.exe 0x005C7A80, the four 0x24-byte records of window 16: accept
   (parameter 1) and cancel (0) on 0x004099B0, then the scroll arrows. */
enum { MapDialogActionCallback = 0x004099B0, FileListScrollCallback = 0x00402980 };
static const uint32_t native_map_dialog_buttons[36] = {
    0x014f0158,0x00220022,0x016d0004,0x00000000,MapDialogActionCallback,0x0051f780,0x00000001,0x00000001,0x00000000,
    0x014f0188,0x00220022,0x016d0004,0x00000004,MapDialogActionCallback,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x007801d0,0x00220022,0x016d0004,0x00000008,FileListScrollCallback,0x0051f780,0x00000001,0x00000000,0x00000000,
    0x012c01d0,0x00220022,0x016d0004,0x0000000c,FileListScrollCallback,0x0051f780,0x00000001,0x00000001,0x00000000,
};

/* The map name 0x00E37078 is the loaded scene's cell: text field 4, which
   0x00540B50 sets up like field 2, and the row choice 0x00402A80 for a
   window other than 13 write it. NULL without a scene. */
static char *map_dialog_name(PharaohWindowsStartupDispatch *dispatch)
{
    char *const cell =
        pharaoh_windows_mission_runtime_map_name_cell(dispatch->mission_runtime);
    PharaohTextInputState *const input = &dispatch->host->text_input;
    if (cell == NULL) return NULL;
    if (input->text_buffers[PHARAOH_STARTUP_TEXT_FIELD_MAP_NAME] != cell) {
        pharaoh_text_input_field_initialize(input, PHARAOH_STARTUP_TEXT_FIELD_MAP_NAME,
            cell, 32, 280, 1, dispatch->host->sprite_tags[634].image_index);
    }
    dispatch->load_save.alternate_name = (uint32_t *)(void *)cell;
    return cell;
}

static void map_dialog_initialize_files(void *user_data, uint8_t maps) /* 0x004CDFF0 */
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    pharaoh_file_selector_initialize(&dispatch->file_selector, maps);
}

/* 0x00409580: the map list, window 16 in load mode. */
static void map_dialog_open_load(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohSettingsActionState ui;
    PharaohMenuSystemState menu;
    if (map_dialog_name(dispatch) == NULL) return;
    memset(&ui, 0, sizeof ui);
    memset(&menu, 0, sizeof menu);
    ui.current_window = dispatch->refresh.current_window_id;
    ui.redraw_requested = dispatch->host->graphics.redraw_requested;
    menu.ui = &ui;
    menu.user_data = dispatch;
    menu.initialize_file_selector = map_dialog_initialize_files;
    pharaoh_menu_custom_maps_open(&menu);
    *dispatch->host->text_input.return_pressed = (int32_t)menu.file_selection_state;
    dispatch->file_dialog_mode = menu.map_selection_active;
    dispatch->map_dialog_unread_cell = menu.file_dialog_latch;
    dispatch->refresh.current_window_id = ui.current_window;
    dispatch->host->graphics.redraw_requested = ui.redraw_requested;
}

static void confirm_select_text(void *user_data, int32_t group, int32_t entry);
static void confirm_select_text_secondary(void *user_data, int32_t group,
    int32_t entry);
static int32_t confirm_message_box(void *user_data, const char *title,
    const char *body, uint32_t type);

static bool map_dialog_food_kinds_valid(void *user_data) /* 0x00409820 */
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const PharaohMissionScene *const scene =
        pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime);
    const PharaohSavedSceneStorage *const saved =
        scene != NULL ? pharaoh_mission_scene_storage(scene) : NULL;
    return saved != NULL && pharaoh_empire_editor_food_kinds_valid(
        (const PharaohEmpireObjectRecord *)(const void *)saved->view.empire_objects);
}

/* 0x00409830: the first failed rule shows its message; a valid map opens
   window 16 in save mode. */
static void map_dialog_validate_and_open_save(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohWindowsStartupHost *const host = dispatch->host;
    const PharaohEditorValidationOperations operations = {
        .user_data = dispatch, .select_text = confirm_select_text,
        .select_text_secondary = confirm_select_text_secondary,
        .message_box = confirm_message_box,
        .food_kinds_valid = map_dialog_food_kinds_valid,
        .initialize_file_selector = map_dialog_initialize_files};
    PharaohEditorValidationMap map;
    memset(&map, 0, sizeof map);
    if (map_dialog_name(dispatch) == NULL ||
        !pharaoh_windows_mission_runtime_bind_map_validation(dispatch->mission_runtime, &map)) {
        pharaoh_windows_diagnostic_log("LostTomb: map validation 0x00409830 unbound\n");
        return;
    }
    map.current_text = &host->text_selection.current;
    map.secondary_text = &dispatch->file_dialog_secondary_text;
    map.input_pending = (uint32_t *)(void *)host->text_input.return_pressed;
    map.current_window = &dispatch->refresh.current_window_id;
    map.dialog_mode = &dispatch->file_dialog_mode;
    map.final_state = &dispatch->map_dialog_unread_cell;
    map.redraw = &host->graphics.redraw_requested;
    map.operations = &operations;
    pharaoh_editor_validate_and_commit(&map);
}

static void confirm_remove_extension(void *user_data, char *name);
static void confirm_append_extension(void *user_data, char *name);
static int32_t confirm_file_exists(void *user_data, const char *path);

static void map_dialog_copy_extension(void *user_data, const char *source,
    char *destination, int32_t count) /* 0x004CBEA0 */
{
    (void)user_data;
    pharaoh_memory_copy_forward((const unsigned char *)source,
        (unsigned char *)destination, count);
}

static void map_dialog_load(void *user_data) /* 0x004DE600 */
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    if (!pharaoh_windows_mission_runtime_load_map(dispatch->mission_runtime))
        pharaoh_windows_diagnostic_log("LostTomb: map load 0x004DE600 unbound\n");
    else pharaoh_windows_diagnostic_log("LostTomb: editor map loaded\n");
}

static void map_dialog_save(void *user_data, const char *path) /* 0x004D5520 */
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    char line[160];
    const int32_t result =
        pharaoh_windows_mission_runtime_save_map(dispatch->mission_runtime, path);
    (void)snprintf(line, sizeof line, "LostTomb: editor map save %s -> %d\n",
        path, (int)result);
    pharaoh_windows_diagnostic_log(line);
}

/* 0x004099B0 with the button parameter 0x00D3B198. */
static void map_dialog_accept(PharaohWindowsStartupDispatch *dispatch, int32_t parameter)
{
    PharaohWindowsStartupHost *const host = dispatch->host;
    char *const name = map_dialog_name(dispatch);
    PharaohEditorMapDialogContext context;
    if (name == NULL) return;
    host->button_parameter = parameter;
    context = (PharaohEditorMapDialogContext){
        .button_parameter = (const uint32_t *)(const void *)&host->button_parameter,
        .window_redraw_requested = &host->graphics.redraw_requested,
        .current_window_id = &dispatch->refresh.current_window_id,
        .map_name = name, .normalize_name = confirm_remove_extension,
        .set_extension = map_dialog_copy_extension,
        .extension = "map",                       /* 0x00576274 */
        .file_name = host->file_path.extension,   /* 0x00E38AEC */
        .finalize_name = confirm_append_extension,
        .path_prefix = "maps\\",                  /* 0x0057626C */
        .dialog_type = &dispatch->file_dialog_mode,
        .file_exists = confirm_file_exists,
        .error_frames = &dispatch->saved_game_error_countdown,
        .load_scenario = map_dialog_load, .load_map_metadata = map_dialog_save,
        .user_data = dispatch};
    pharaoh_editor_map_dialog_action(&context);
    host->current_window_id = dispatch->refresh.current_window_id;
}

static void map_dialog_button_action(void *user_data, uint32_t action)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const int32_t parameter =
        (int32_t)dispatch->file_dialog_button_input.primary_parameter;
    dispatch->host->button_parameter = parameter;
    if (action == (uint32_t)MapDialogActionCallback) {
        map_dialog_accept(dispatch, parameter);
    } else if (action == (uint32_t)FileListScrollCallback) {
        pharaoh_windows_startup_dispatch_scroll_file_list(dispatch, parameter);
    }
}

/* 0x004D4E20 over the loaded scene. Without a mission there is no scene to
   write, which the native dialog cannot reach either; that reports once. */
static void confirm_save_game(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    if (dispatch->mission_runtime != NULL) {
        (void)pharaoh_windows_mission_runtime_save_file(
            dispatch->mission_runtime, path);
        return;
    }
    if (dispatch->file_dialog_save_reported != 0) return;
    dispatch->file_dialog_save_reported = 1;
    pharaoh_windows_diagnostic_log(
        "LostTomb: saved-game write has no loaded scene\n");
}

/* 0x00516A20 builds "save\<player name>.dat" into 0x00EADDA0 from the name
   cell 0x00E38E74 and returns that buffer; it is the profile path, not the
   replay path 0x00700998 the caller filled just before. */
static const char *confirm_record_path(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    return pharaoh_player_record_path(dispatch->file_dialog_record_path,
        dispatch->player_selection.player_name);
}

/* 0x0041BAE0 on the campaign index 0x006FDD08. The host keeps the loaded
   campaign and the runtime copy the missions read; both unlock. */
void pharaoh_windows_startup_host_unlock_campaign(PharaohWindowsStartupHost *host)
{
    pharaoh_campaign_unlock_all(&host->campaign.index);
    pharaoh_campaign_unlock_all(&host->campaign_index);
}

/* 0x00516A20 (the profile path from the name cell 0x00E38E74) and
   0x0041B8A0 (the profile write). */
void pharaoh_windows_startup_host_save_profile(PharaohWindowsStartupHost *host)
{
    char path[260];
    pharaoh_player_record_path(path, host->settings.player_name);
    (void)pharaoh_campaign_profile_save(&host->campaign, &campaign_profile_files, path);
}

/* 0x0041B8A0 over the campaign 0x006FDD08 and its 12-word tail. */
static void confirm_save_profile(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    (void)pharaoh_campaign_profile_save(&dispatch->host->campaign,
        &campaign_profile_files, path);
}

static void file_dialog_confirm(PharaohWindowsStartupDispatch *dispatch,
    int32_t parameter)
{
    PharaohWindowsStartupHost *const host = dispatch->host;
    /* 0x007056B8 belongs to the city tooltip while a game is up. */
    int32_t *const tooltip_focus =
        pharaoh_windows_city_ui_tooltip_focus_cell(host);
    uint8_t *const replay =
        pharaoh_windows_mission_runtime_replay_cell(dispatch->mission_runtime);
    const PharaohFileDialogConfirmOperations operations = {
        dispatch, confirm_remove_extension, confirm_append_extension,
        confirm_player_directory, confirm_file_exists, confirm_close_sound,
        replay_load_saved_game, confirm_delete_save, confirm_open_file,
        confirm_close_file,
        confirm_select_text, confirm_select_text_secondary,
        confirm_message_box, confirm_save_game, confirm_record_path,
        confirm_save_profile
    };
    PharaohFileDialogConfirmContext context;

    host->button_parameter = parameter;
    context.button = &host->button_parameter;
    context.read_mode = "r";
    context.focus_a = &dispatch->file_dialog_focus_7056c4;
    context.focus_b = &dispatch->file_dialog_focus_7056c8;
    context.focus_c = tooltip_focus != NULL ? tooltip_focus :
        &dispatch->file_dialog_focus_7056b8;
    context.focus_d = &dispatch->file_dialog_focus_7056c0;
    context.last_window = &dispatch->refresh.current_window_id;
    context.previous_window = (const uint8_t *)(const void *)
        &dispatch->menu_load_return_window;
    context.redraw = &host->graphics.redraw_requested;
    context.file_name = (char *)(void *)dispatch->file_dialog_name;
    context.extension = host->file_path.extension;
    context.mode = &dispatch->file_dialog_mode;
    context.error = &dispatch->saved_game_error_countdown;
    context.current_text = &host->text_selection.current;
    context.secondary_text = &dispatch->file_dialog_secondary_text;
    context.campaign_replay = replay != NULL ? replay :
        &dispatch->file_dialog_replay_fallback;
    context.replay_path = dispatch->file_dialog_replay_path;
    context.last_file = dispatch->file_dialog_last_name;
    pharaoh_file_dialog_confirm(&context, &operations);
    host->current_window_id = dispatch->refresh.current_window_id;
}

static void replay_begin_briefing(void *user_data)
{
    campaign_menu_begin_briefing(user_data);
}

static void replay_show_main_menu(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohWindowsStartupHost *const host = dispatch->host;
    if (host->open_main_menu == NULL) return;
    host->open_main_menu(host->open_main_menu_user);
    dispatch->refresh.current_window_id = host->current_window_id;
}

static const char *replay_player_directory(void *user_data)
{
    PharaohWindowsStartupDispatch *dispatch = user_data;
    return pharaoh_player_directory_path(dispatch->file_dialog_directory,
        dispatch->player_selection.player_name);
}

static void *replay_open_file(void *user_data, const char *path,
    const char *mode)
{
    return main_menu_open_file(user_data, path, mode);
}

static void replay_close_file(void *user_data, void *file)
{
    (void)main_menu_close_file(user_data, file);
}

/* File row 2 (native 0x00418510). Its globals: 0x00E38EBC scenario mode,
   0x006059E8 pending load, 0x007027B4 game-is-replay, 0x006FDCB4 briefing,
   0x00605A3C and 0x006DE515 selection, 0x00E37078 custom-map name,
   0x00E38DDA window and 0x00E38DCA redraw; the save path comes from
   0x005169C0. */
void pharaoh_windows_startup_dispatch_mission_replay(
    PharaohWindowsStartupDispatch *dispatch)
{
    int32_t *const tool =
        pharaoh_windows_mission_runtime_tool_cell(dispatch->mission_runtime);
    uint8_t *const replay =
        pharaoh_windows_mission_runtime_replay_cell(dispatch->mission_runtime);
    const char *const map_name =
        pharaoh_windows_mission_runtime_map_name_cell(dispatch->mission_runtime);
    if (replay == NULL) {
        pharaoh_windows_diagnostic_log(
            "LostTomb: replay row has no loaded scene for 0x007027B4\n");
        return;
    }
    PharaohMissionReplayState state = {
        .scenario_mode = dispatch->host->settings.is_custom_scenario,
        .game_is_replay = replay,
        /* 0x00E37078: the loaded game's map name, which a saved game
           restores; the dialog copy stands in only before a scene loads. */
        .scenario_filename = map_name != NULL ? map_name :
            (const char *)(const void *)dispatch->file_dialog_alternate_name,
        .pending_load = (uint32_t *)(void *)(tool != NULL ? tool :
            (int32_t *)(void *)&dispatch->file_dialog_tool_fallback),
        .briefing_flag = &dispatch->mission_briefing_flag_6fdcb4,
        .selection_flag = dispatch->menu_selection_flag_605a3c,
        .selection_byte = &dispatch->menu_selection_flag_6de515,
        .current_window_id = &dispatch->refresh.current_window_id,
        .redraw_requested = &dispatch->host->graphics.redraw_requested
    };
    const PharaohMissionReplayOperations operations = {
        .user_data = dispatch,
        .open_file = replay_open_file,
        .close_file = replay_close_file,
        .load_saved_game = replay_load_saved_game,
        .show_main_menu = replay_show_main_menu,
        .begin_briefing = replay_begin_briefing,
        .load_custom_map = replay_load_custom_map,
        .player_directory = replay_player_directory
    };
    pharaoh_mission_replay(&state, &operations);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

/* ---- 0x00418640: the won mission's result screen 0x33 advances ---- */
static const char *advance_record_path(void *user_data) /* 0x00516A20 */
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    return pharaoh_player_record_path(dispatch->mission_advance_profile_path,
        dispatch->host->settings.player_name);
}

static uint8_t advance_save_profile(void *campaign, const char *path) /* 0x0041B8A0 */
{
    return pharaoh_campaign_profile_save(campaign, &campaign_profile_files, path);
}

static void advance_select_text(void *user_data, int32_t group, int32_t entry)
{
    (void)exit_box_select_text(user_data, group, entry); /* 0x004CC110 */
}

static void advance_store_records(void *user_data) /* 0x004188F0 */
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohWindowsStartupHost *const host = dispatch->host;
    const PharaohMissionScene *const scene =
        pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime);
    PharaohMissionRecordsState *const records =
        pharaoh_windows_mission_runtime_mission_records(dispatch->mission_runtime);
    PharaohMissionSpecialPositions *const positions =
        pharaoh_windows_mission_runtime_special_positions(dispatch->mission_runtime);
    if (scene == NULL || records == NULL || positions == NULL) return;
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(scene);
    const PharaohScenarioPlayerRuntime *const player =
        &saved->view.players[*saved->view.current_player];
    const PharaohMissionMonumentRecord *const formations =
        pharaoh_saved_scene_native_address(saved, 0x00bcb9c8u, 50u * 0x90u);
    PharaohMissionRecordState state = {
        .settings = &host->settings,
        .stored_personal_savings = (uint32_t *)(void *)&records->finished.savings,
        .monuments = formations, .monument_count = 50,
        .buildings = (const PharaohMissionBuildingRecord *)(const void *)saved->view.buildings,
        .building_count = 4000,
        .winners = (PharaohMissionWinner *)(void *)records->finished.legions, /* 0x006FDCBC */
        .special_positions = positions,
        .current_text = (const char *const *)&host->text_selection.current,
        .campaign = &host->campaign
    };
    const PharaohMissionRecordOperations operations = {
        dispatch, advance_select_text, advance_record_path, advance_save_profile
    };
    if (formations == NULL) return;
    state.current_personal_savings = (uint32_t)player->personal_savings; /* 0x00EA5CC0 */
    pharaoh_mission_records_store(&state, &operations);
}

static void advance_show_map_selection(void *user_data) { map_selection_show(user_data); }

/* The continue 0x00418220 of window 0x34 reaches 0x004188F0 and 0x004181E0. */
static void mission_choice_store_records(void *user_data)
{
    advance_store_records(user_data);
}

static void mission_choice_begin_briefing(void *user_data)
{
    campaign_menu_begin_briefing(user_data);
}

static void advance_play_video(void *player, const char *path, int32_t x, int32_t y)
{
    (void)campaign_menu_play_video(player, path, x, y); /* 0x00413580 */
}

static void mission_advance_hook(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    PharaohWindowsStartupHost *const host = dispatch->host;
    const PharaohMissionScene *const scene =
        pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime);
    uint8_t *const replay =
        pharaoh_windows_mission_runtime_replay_cell(dispatch->mission_runtime);
    if (scene == NULL || replay == NULL) {
        pharaoh_windows_diagnostic_log("LostTomb: mission advance has no loaded scene\n");
        return;
    }
    const PharaohSavedSceneStorage *const saved = pharaoh_mission_scene_storage(scene);
    PharaohScenarioPlayerRuntime *const player =
        &saved->view.players[*saved->view.current_player];
    uint32_t *const undo = pharaoh_mission_scene_undo(scene)->available; /* 0x00BC9694 */
    uint32_t *const overlay = pharaoh_saved_scene_native_address(saved, 0x00e94e0cu, 4);
    uint32_t unused_a = 0, unused_b = 0;
    const uint32_t kingdom = (uint32_t)player->kingdom_rating; /* 0x00EA5B48 */
    const uint32_t savings = (uint32_t)player->personal_savings; /* 0x00EA5CC0 */
    PharaohMissionAdvanceState state = {
        .index = &host->campaign.index, .settings = &host->settings,
        .current_city_value_a = kingdom, .current_city_value_b = savings,
        .last_city_value_a = (uint32_t *)(void *)&host->settings.starting_favor,
        .last_city_value_b = (uint32_t *)(void *)&host->settings.personal_savings_last_mission,
        .mission_run_count = (uint32_t *)(void *)&host->settings.current_mission_id,
        .scenario_mode = host->settings.is_custom_scenario,
        .game_is_replay = replay,
        .city_end_values = (uint32_t *)(void *)&player->countdown_active, /* 0x00EA5D40 */
        .selection_flag = dispatch->menu_selection_flag_605a3c,
        .selection_byte = &dispatch->menu_selection_flag_6de515,
        .map_campaign_mode = (uint32_t *)(void *)&dispatch->custom_map_selection.map_list,
        .map_mode = &dispatch->menu_map_mode_704dac,
        .selected_choice = &host->campaign_status,
        .latest_period = &dispatch->menu_field_7027b0,
        .selected_period = &dispatch->menu_field_7027ac,
        .campaign_menu_mode = &dispatch->menu_campaign_mode_6fdc98,
        .current_window_id = &dispatch->refresh.current_window_id,
        .redraw_requested = &host->graphics.redraw_requested,
        .simulation_flag_a = undo != NULL ? undo : &unused_a,
        .simulation_flag_b = overlay != NULL ? overlay : &unused_b,
        .screen_width = host->graphics.screen_width,
        .screen_height = host->graphics.screen_height,
        .campaign = &host->campaign,
        .buildings = (const PharaohMissionBuildingRecord *)(const void *)saved->view.buildings,
        .building_count = 4000,
        .special_positions = pharaoh_windows_mission_runtime_special_positions(
            dispatch->mission_runtime),
        .video_player = dispatch,
        .win_movie_small = "Binks\\low\\win_grand_small.bik",  /* 0x0057BFF8 */
        .win_movie_big = "Binks\\high\\win_grand_big.bik"      /* 0x0057BFD8 */
    };
    const PharaohMissionAdvanceOperations operations = {
        .user_data = dispatch, .record_path = advance_record_path,
        .save_profile = advance_save_profile, .store_mission_records = advance_store_records,
        .show_map_selection = advance_show_map_selection,
        .begin_briefing = campaign_menu_begin_briefing,
        .play_video = advance_play_video, .show_main_menu = replay_show_main_menu
    };
    {
        char line[96];
        (void)snprintf(line, sizeof line, "LostTomb: mission advance (replay %u, link %d)\n",
            (unsigned)*replay, (int)host->settings.campaign_link);
        pharaoh_windows_diagnostic_log(line);
    }
    pharaoh_mission_advance(&state, &operations);
    /* The briefing reads the working copy of the index the profile saved. */
    host->campaign_index = host->campaign.index;
    host->current_window_id = dispatch->refresh.current_window_id;
}

static int32_t replay_custom_map_exists(void *user_data, const char *path)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const PharaohFileExistsMediaFallbackContext files = {
        &dispatch->host->file_size, &dispatch->host->media_root,
        &dispatch->host->directory_reset
    };
    const PharaohMapFileExistsContext context = {
        &dispatch->host->file_path, &files, "map" /* 0x00576274 */
    };
    char copy[100];
    (void)strncpy_s(copy, sizeof copy, path, _TRUNCATE);
    return pharaoh_scenario_map_exists(&context, copy) ? 1 : 0;
}

static void *replay_available_open(void *user_data, const char *path,
    const char *mode)
{
    return replay_open_file(user_data, path, mode);
}

static int32_t replay_available_close(void *user_data, void *file)
{
    replay_close_file(user_data, file);
    return 0;
}

/* 0x004183D0: a custom map needs its map file, a replayed campaign mission
   its replay autosave. */
static uint8_t mission_replay_available_hook(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    const char *const map_name =
        pharaoh_windows_mission_runtime_map_name_cell(dispatch->mission_runtime);
    const PharaohMissionReplayAvailabilityState state = {
        .scenario_mode = (int32_t)dispatch->host->settings.is_custom_scenario,
        .game_is_replay = *game_is_replay_cell(dispatch),
        .scenario_filename = map_name != NULL ? map_name : dispatch->host->scenario_name,
        .maps_prefix = "maps\\",                /* 0x0057626C */
        .path_separator = "\\",                 /* 0x005761D0 */
        .replay_save_name = "autosave_replay.sav",  /* 0x0057BFC4 */
        .read_mode = "rb"                           /* 0x005763BC */
    };
    const PharaohMissionReplayAvailabilityOperations operations = {
        dispatch, replay_custom_map_exists, replay_player_directory,
        replay_available_open, replay_available_close
    };
    return pharaoh_mission_replay_available(&state, &operations);
}

static void mission_replay_hook(void *user_data)
{
    pharaoh_windows_startup_dispatch_mission_replay(user_data);
}

static void dispatch_main_menu_action(
    PharaohWindowsStartupDispatch *dispatch, int32_t action)
{
    PharaohMainMenuActionState state = { 0 };
    const PharaohMainMenuActionOperations operations = {
        dispatch, main_menu_stop_sound, NULL,
        main_menu_has_campaign_history, main_menu_confirm_campaign_restart,
        main_menu_open_map_selection, main_menu_open_saved_game_dialog,
        front_menu_open_player_selection
    };
    const PharaohMainMenuActionContext context = {
        &state, &operations, dispatch->host->campaign.saved_game_path
    };

    /* Loading an existing selected save requires the native save-state reader,
       which has no typed owner in restore/clean yet. */
    if (action == 0 &&
        dispatch->main_menu_window.selected_save_available != 0) return;

    state.window_state = &dispatch->main_menu_window;
    state.current_window_id = &dispatch->refresh.current_window_id;
    state.redraw_requested = &dispatch->host->graphics.redraw_requested;
    state.selection_flag_605a3c = dispatch->menu_selection_flag_605a3c;
    state.selection_flag_6de515 = &dispatch->menu_selection_flag_6de515;
    state.main_menu_field_7027ac = &dispatch->menu_field_7027ac;
    state.main_menu_field_7027b0 = &dispatch->menu_field_7027b0;
    state.campaign_mode_6fdc98 = &dispatch->menu_campaign_mode_6fdc98;
    state.campaign_mode_e38ebc = (uint32_t *)(void *)&dispatch->host->settings.is_custom_scenario;
    state.map_mode_704dac = &dispatch->menu_map_mode_704dac;
    state.map_changed_704db0 = (uint32_t *)(void *)&dispatch->custom_map_selection.map_list;
    state.load_dialog_return_window = &dispatch->menu_load_return_window;
    pharaoh_main_menu_dispatch_action(&context, action);
    if (action == 4 && dispatch->player_profile_files.count == 0) {
        dispatch->refresh.current_window_id = WindowNameInput;
    }
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

static void dispatch_front_menu_action(
    PharaohWindowsStartupDispatch *dispatch, int32_t action)
{
    PharaohGenericButtonInputState input_state = { 0 };
    PharaohFrontMenuActionState state = { 0 };
    const PharaohFrontMenuActionOperations operations = {
        dispatch,
        front_menu_open_player_selection,
        front_menu_show_window,
        front_menu_shell_execute,
        front_menu_open_custom_maps,
        front_menu_open_high_scores,
        front_menu_post_message
    };
    PharaohFrontMenuActionContext context;

    input_state.selected_primary_parameter = action;
    state.input_state = &input_state;
    state.action_active = &dispatch->front_menu_action_active;
    state.menu_action_reset = &dispatch->front_menu_action_reset;
    state.continue_campaign_pending = &dispatch->continue_campaign_pending;
    /* 0x00E38EBC is the settings' scenario mode the start 0x005405B0 reads,
       as the main menu's custom-map row binds it. */
    state.campaign_flow_mode =
        (uint32_t *)(void *)&dispatch->host->settings.is_custom_scenario;
    state.map_selection_returns_to_front_menu =
        dispatch->menu_selection_flag_605a3c;
    state.save_selection_mode = &dispatch->save_selection_mode;
    state.map_selection_campaign_mode = (uint32_t *)(void *)&dispatch->custom_map_selection.map_list;
    state.map_selection_mode = &dispatch->menu_map_mode_704dac;
    state.current_window_id = &dispatch->refresh.current_window_id;
    state.window = &dispatch->host->window_startup.window.window;
    state.open_operation = "open";
    state.support_website = "www.gog.com";
    context.state = &state;
    context.operations = &operations;
    dispatch->front_menu_action_active = 1;
    pharaoh_front_menu_dispatch_action(&context);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
}

static void open_main_menu_hook(void *user_data)
{
    open_selected_player_menu(user_data);
}

/* File row 0 (0x004023A0) in entry mode 1 opens 0x00516BB0 and 0x00516990. */
/* The window 0x00538CD0 stores while its box is up. */
enum { WindowModalMessageBox = 0x54 };

/* One frame of the modal box for an owner that runs 0x00538CD0 itself; the
   box is the exit box, so the escape key does not open a second one. */
static int32_t modal_box_run_frame(void *user_data, const char *title,
    const char *body, uint32_t type)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    int32_t result;
    dispatch->exit_message_box_active = 1;
    dispatch->host->current_window_id = WindowModalMessageBox;
    result = exit_box_run_frame(user_data, title, body, type);
    if (result != -1) dispatch->exit_message_box_active = 0;
    return result;
}

/* The editor's empire button 0x00409FA0 shows 0x00538CD0 at 640x480. */
static void bind_modal_box(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohMessageBoxState *const box = &dispatch->exit_message_box;
    if (dispatch->exit_message_box_active == 0) {
        memset(box, 0, sizeof(*box));
        box->screen_width = dispatch->host->graphics.render_width;
        box->screen_height = dispatch->host->graphics.render_height;
        box->title_font = 640;
        box->body_font = 635;
        box->title_draw_font = 641;
        dispatch->message_box_display_unavailable = 0;
        dispatch->message_box_display_ready = 1;
    }
    dispatch->modal_box = (PharaohMessageBoxModalState){ .box = box,
        .current_window_id = &dispatch->refresh.current_window_id,
        .redraw_request = &dispatch->host->graphics.redraw_requested,
        .post_close_requested = &dispatch->exit_post_close_requested,
        .display_unavailable = &dispatch->message_box_display_unavailable,
        .display_ready = &dispatch->message_box_display_ready };
    dispatch->modal_box_operations = (PharaohMessageBoxModalOperations){
        .user_data = dispatch, .has_message = exit_box_has_message,
        .get_translate_dispatch = exit_box_get_dispatch_message,
        .wait_message = exit_box_wait_message, .run_frame = modal_box_run_frame,
        .post_close = exit_box_post_close };
    pharaoh_windows_mission_runtime_bind_message_box(dispatch->mission_runtime,
        &dispatch->modal_box, &dispatch->modal_box_operations);
    /* The message dialog close 0x004C7F30 stops the window video 0x00539170. */
    pharaoh_windows_mission_runtime_bind_message_video(dispatch->mission_runtime,
        &dispatch->video, &dispatch->movie_stop);
}

static void bind_restart_hooks(PharaohWindowsStartupDispatch *dispatch)
{
    bind_modal_box(dispatch);
    PharaohWindowsMenuRestartCells *const cells =
        pharaoh_windows_city_ui_restart_cells(dispatch->host);
    if (cells == NULL) return;
    cells->open_player_selection = front_menu_open_player_selection;
    cells->open_selected_player_menu = open_main_menu_hook;
    cells->front_end_user = dispatch;
}

int32_t pharaoh_windows_startup_dispatch_bind(
    PharaohWindowsStartupDispatch *dispatch, PharaohWindowsStartupHost *host)
{
    memset(dispatch, 0, sizeof(*dispatch));
    dispatch->host = host;
    dispatch->menu_selection_flag_605a3c = &host->editor_flag_605a3c;
    host->open_main_menu = open_main_menu_hook;
    host->open_main_menu_user = dispatch;
    host->native_force_refresh = &dispatch->refresh.force_refresh;
    host->game_input = &dispatch->game_input;
    pharaoh_windows_display_mode_bind(host, &dispatch->refresh.current_window_id);
    /* Native 00540B50 field1 binding, using the actual loaded small-font ID. */
    pharaoh_text_input_field_initialize(&host->text_input, 1,
        dispatch->player_selection.player_name, 31, 104, 1,
        host->sprite_tags[634].image_index);
    /* Native 00540B50 field 2: the saved-game dialog name buffer 00E37100,
       32 characters wide 280, which 0x00402450/40/630 activate. */
    pharaoh_text_input_field_initialize(&host->text_input, 2,
        (char *)(void *)dispatch->file_dialog_name, 32, 280, 1,
        host->sprite_tags[634].image_index);
    /* Startup 0x004149D0 puts text 9/6 into the name field 0x00E37100 and
       the last saved name 0x00E370BC; the host loaded it before this bind
       into its startup copies, so the dialog cells take it over here.
       0x00402450/40/630 then copy 0x00E370BC into the field. */
    (void)strncpy_s((char *)(void *)dispatch->file_dialog_name,
        sizeof(dispatch->file_dialog_name), host->default_name_2, _TRUNCATE);
    (void)strncpy_s(dispatch->file_dialog_last_name,
        sizeof(dispatch->file_dialog_last_name), host->default_name_3,
        _TRUNCATE);
    pharaoh_file_list_initialize(&dispatch->player_profile_files);
    pharaoh_file_list_initialize(&dispatch->saved_game_files);
    /* One cell per native global of the saved-game dialog: the list 6057C8,
       the count 6059F8, the scroll 6059F4, the selection 6059F0 and the
       notice byte D3B1B3 are the cells the window 13 owner already uses. */
    dispatch->file_selector.files = &dispatch->saved_game_files;
    dispatch->file_selector.file_count = &dispatch->saved_game_count;
    dispatch->file_selector.first_visible =
        (uint32_t *)(void *)&dispatch->saved_game_first_visible;
    dispatch->file_selector.selected_file =
        (uint32_t *)(void *)&dispatch->saved_game_selected_row;
    dispatch->file_selector.selection_active =
        &dispatch->saved_game_error_countdown;
    dispatch->file_selector.slot_6059ec = &dispatch->saved_game_slot_6059ec;
    dispatch->file_selector.slot_e36efc = &dispatch->saved_game_slot_e36efc;
    dispatch->file_selector.family_directory = dispatch->file_dialog_directory;
    dispatch->file_selector.player_name = host->settings.player_name;
    dispatch->load_save.current_screen = &dispatch->refresh.current_window_id;
    dispatch->load_save.redraw_requested = &host->graphics.redraw_requested;
    dispatch->load_save.dialog_mode = &dispatch->file_dialog_mode;
    dispatch->load_save.return_screen = &dispatch->menu_load_return_window;
    dispatch->load_save.button_parameter =
        (const uint32_t *)(const void *)&host->button_parameter;
    dispatch->load_save.load_name = dispatch->file_dialog_name;
    dispatch->load_save.alternate_name = dispatch->file_dialog_alternate_name;
    dispatch->load_save.default_name = dispatch->file_dialog_last_name;
    _Static_assert(sizeof(dispatch->file_dialog_buttons) ==
        sizeof(native_file_dialog_buttons), "native 0x24-byte records");
    memcpy(dispatch->file_dialog_buttons, native_file_dialog_buttons,
        sizeof(dispatch->file_dialog_buttons));
    _Static_assert(sizeof(dispatch->map_dialog_buttons) ==
        sizeof(native_map_dialog_buttons), "native 0x24-byte records");
    memcpy(dispatch->map_dialog_buttons, native_map_dialog_buttons,
        sizeof(dispatch->map_dialog_buttons));
    dispatch->load_save.selector = &dispatch->file_selector;
    dispatch->load_save.text_input = &host->text_input;
    dispatch->player_selection.profiles = &dispatch->player_profile_files;
    /* 0x00E38E74 is one cell: the player-selection editor and the save
       paths 0x005169C0/0x00516A20 read and write the settings record's own
       name, so this state holds no second copy. */
    dispatch->player_selection.player_name = dispatch->host->settings.player_name;
    dispatch->player_selection.selected_profile = 0;
    dispatch->player_selection.redraw = &dispatch->host->graphics.redraw_requested;
    dispatch->player_selection.record_path = dispatch->player_record_path;
    dispatch->player_selection.directory_path = dispatch->player_directory_path;
    pharaoh_file_list_initialize(&dispatch->custom_map_files);
    dispatch->custom_map_selection.files = &dispatch->custom_map_files;
    dispatch->custom_map_selection.mission_ids =
        dispatch->custom_map_mission_ids;
    dispatch->custom_map_file_index.use_builtin =
        &dispatch->custom_map_selection.map_list;
    dispatch->custom_map_file_index.builtin_count =
        &host->campaign.mission_name_count;
    dispatch->custom_map_selection.file_index =
        &dispatch->custom_map_file_index;
    dispatch->custom_map_selection.campaign = &host->campaign;
    dispatch->custom_map_selection.file_paths = &host->file_path;
    dispatch->custom_map_selection.selected_file = 0;
    pharaoh_high_scores_bind_campaign(&dispatch->high_scores,
        &host->campaign);
    pharaoh_windows_startup_host_bind_high_scores(host,
        &dispatch->high_scores_operations);
    host->high_scores = &dispatch->high_scores;
    host->high_scores_operations = &dispatch->high_scores_operations;
    host->mission_advance_user = dispatch;
    host->mission_advance = mission_advance_hook;
    host->mission_replay_user = dispatch;
    host->mission_replay = mission_replay_hook;
    host->mission_replay_available = mission_replay_available_hook;
    host->replay_save_path = dispatch->file_dialog_replay_path;
    if (pharaoh_windows_smacker_open_library(&dispatch->smacker) == 0) {
        return 0;
    }
    dispatch->smacker.graphics = &host->graphics;
    dispatch->smacker.status_state = &host->log_format_state;
    dispatch->smacker.status_operations = &host->log_format_operations;
    pharaoh_windows_smacker_bind_operations(&dispatch->smacker,
        &dispatch->movie_open, &dispatch->movie_draw, &dispatch->movie_stop);
    dispatch->refresh.current_window_id = host->current_window_id;
    dispatch->refresh.last_refresh_tick = pharaoh_windows_tick_count_ms();
    dispatch->refresh_operations.user_data = dispatch;
    dispatch->refresh_operations.time_get_time = frame_clock;
    dispatch->refresh_operations.present_graphics = present_frame;
    dispatch->refresh_operations.screen_fade_step = refresh_screen_fade_step;
    dispatch->refresh_operations.draw_sidebar_background =
        refresh_draw_sidebar_background;
    dispatch->refresh.screen_fade = &host->graphics.surface_context;
    pharaoh_windows_city_keys_bind_lists(dispatch);
    dispatch->platform_measurement.display_mode = host->settings.display_mode;
    dispatch->platform_measurement_operations = (PharaohPlatformMeasurementOperations){
        dispatch, frame_clock, &dispatch->refresh, &dispatch->refresh_operations};
    pharaoh_platform_measure_speed(&dispatch->platform_measurement,
        &dispatch->platform_measurement_operations);
    host->platform_combined_elapsed_ms =
        &dispatch->platform_measurement.combined_elapsed_ms;
    dispatch->entry.entry_result_slot_0 = &dispatch->entry_results[0];
    dispatch->entry.entry_result_slot_1 = &dispatch->entry_results[1];
    dispatch->entry.entry_result_slot_2 = &dispatch->entry_results[2];
    dispatch->entry.entry_result_slot_3 = &dispatch->entry_results[3];
    dispatch->entry.input_mode = &dispatch->input_mode;
    dispatch->entry.redraw_requested = &host->graphics.redraw_requested;
    dispatch->input.mouse_x_ui = &dispatch->mouse_x_ui;
    dispatch->input.mouse_y_ui = &dispatch->mouse_y_ui;
    dispatch->transition.input = &dispatch->input;
    dispatch->transition.video = &dispatch->video;
    dispatch->timed_transition.advance_input =
        &dispatch->input.mouse_right_went_up;
    dispatch->timed_transition.current_window_id =
        &dispatch->refresh.current_window_id;
    dispatch->timed_transition.deadline_tick =
        &dispatch->timed_transition_deadline;
    dispatch->timed_transition.started_tick =
        &dispatch->timed_transition_started;
    /* The window is the low byte of the native DWORD. */
    dispatch->timed_transition.next_window_id =
        (const uint8_t *)&dispatch->timed_transition_next_window;
    dispatch->timed_transition.redraw_requested =
        &host->graphics.redraw_requested;
    dispatch->timed_transition.clock_user_data = dispatch;
    dispatch->timed_transition.get_tick_count = frame_clock;
    dispatch->transition.timed_transition = &dispatch->timed_transition;
    dispatch->video.redraw_requested = &host->graphics.redraw_requested;
    dispatch->high_scores.origin_x = (host->graphics.render_width - 640) / 2;
    dispatch->high_scores.origin_y = (host->graphics.render_height - 480) / 2;
    dispatch->high_scores.title_font = 640;
    dispatch->high_scores.normal_font = 635;
    dispatch->high_scores.small_font = 634;
    dispatch->high_scores.empty_font = 636;
    dispatch->high_scores.panel_image_base =
        (int32_t)host->sprite_tags[284].image_index;
    dispatch->high_scores.scroll_button_image_base =
        (int32_t)host->sprite_tags[365].image_index;
    dispatch->high_scores.redraw_request = &host->graphics.redraw_requested;
    dispatch->high_scores.current_window_id =
        &dispatch->refresh.current_window_id;
    dispatch->high_scores.records = dispatch->high_score_records;
    dispatch->high_scores.text_cursor_x = host->text_input.drawing.cursor_x;
    dispatch->high_scores.score_suffix = " ";
    dispatch->video.graphics_refresh_state = &dispatch->refresh;
    dispatch->video.graphics_refresh_operations = &dispatch->refresh_operations;
    dispatch->video.front_surface = &host->graphics.primary_surface;
    dispatch->video.back_surface = &host->graphics.back_buffer_surface;
    dispatch->video.lock_description = &dispatch->movie_lock_description;
    dispatch->video.display_surface_format =
        host->graphics.surface_context.pixel_format == 1 ? 0x565u : 0x555u;
    dispatch->video.audio_driver = NULL;
    memcpy(&dispatch->video.audio_driver, &host->sound.state.wave_device,
        sizeof(host->sound.state.wave_device));
    dispatch->video.movie_audio_setting = host->settings.sound_speech_enabled;
    dispatch->transition.entry_state = &dispatch->entry;
    dispatch->transition.screen_width = host->graphics.screen_width;
    dispatch->transition.screen_height = host->graphics.screen_height;
    dispatch->transition.display_context = host;
    dispatch->transition.clear_video_buffer = clear_video_buffer;
    host->window_video_user = dispatch;
    host->window_video_mode = &dispatch->video.video_system_state;
    host->window_video_clear = window_video_clear;
    host->window_video_start = window_video_start;
    dispatch->transition.video_operations = &dispatch->movie_open;
    dispatch->transition.video_stop_operations = &dispatch->movie_stop;
    dispatch->transition.video_dialog_overlay_active = &dispatch->dialog_active;
    dispatch->transition.video_dialog_input_user_data = dispatch;
    dispatch->transition.dispatch_video_dialog_input = video_dialog_input;
    return 1;
}

void pharaoh_windows_startup_dispatch_close(
    PharaohWindowsStartupDispatch *dispatch)
{
    if (dispatch->transition.video != NULL &&
        dispatch->transition.video->playback_active != 0) {
        pharaoh_smacker_window_video_stop(dispatch->transition.video,
            &dispatch->movie_stop);
    }
    pharaoh_windows_mission_runtime_destroy(dispatch->mission_runtime);
    dispatch->mission_runtime = NULL;
    pharaoh_windows_city_ui_release(dispatch->host);
    pharaoh_windows_game_input_close(&dispatch->game_input,dispatch->host);
    pharaoh_file_list_destroy(&dispatch->player_profile_files);
    pharaoh_file_list_destroy(&dispatch->saved_game_files);
    pharaoh_file_list_destroy(&dispatch->custom_map_files);
    pharaoh_windows_smacker_close_library(&dispatch->smacker);
}

/* Native 0x00516AB0, through its C translation: the clicked row is the
   button parameter the native reads. */
static void load_clicked_player_profile(
    PharaohWindowsStartupDispatch *dispatch, int32_t visible_row)
{
    PharaohPlayerProfileActions actions;

    dispatch->player_clicked_row = visible_row;
    player_profile_actions_bind(dispatch, &actions);
    pharaoh_player_profile_load_clicked(&actions);
}

void pharaoh_windows_startup_dispatch_mouse(
    PharaohWindowsStartupDispatch *dispatch, UINT message, LPARAM lparam)
{
    /* Diagnostic-only: a scripted mouse is the only mouse; the real cursor's
       messages would move the sample and the placement anchor between
       scripted updates. */
    if (pharaoh_windows_game_input_diagnostic_mouse_active() != 0) return;
    pharaoh_windows_game_input_message(&dispatch->game_input,(uint32_t)message,(intptr_t)lparam);
    if (message == WM_MOUSEMOVE || message == WM_LBUTTONDOWN ||
        message == WM_RBUTTONDOWN || message == WM_LBUTTONUP || message == WM_RBUTTONUP) {
        dispatch->input.mouse_x = GET_X_LPARAM(lparam);
        dispatch->input.mouse_y = GET_Y_LPARAM(lparam);
    }
    if (message == WM_LBUTTONDOWN) {
        dispatch->left_press_active = 1;
        dispatch->left_press_window = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 1;
        dispatch->mouse_button_state = 0xf1;
        /* Native4CF210 emits the sound once on the sampled press edge. */
    }
    if (message == WM_RBUTTONDOWN) {
        dispatch->right_press_active = 1;
        dispatch->right_press_window = dispatch->refresh.current_window_id;
        dispatch->mouse_button_state = 0xf3;
    }
    if (message == WM_LBUTTONUP) {
        if (dispatch->left_press_active != 0 &&
            dispatch->left_press_window == dispatch->refresh.current_window_id) {
            dispatch->input.mouse_left_went_up = 1;
            dispatch->input.video_input_flag_a = 1;
        }
        dispatch->left_press_active = 0;
        dispatch->mouse_button_state = 0xf2;
    }
    if (message == WM_RBUTTONUP) {
        if (dispatch->right_press_active != 0 &&
            dispatch->right_press_window == dispatch->refresh.current_window_id) {
            dispatch->input.mouse_right_went_up = 1;
            dispatch->input.video_input_flag_b = 1;
        }
        dispatch->right_press_active = 0;
        dispatch->mouse_button_state = 0xf0;
        if (dispatch->right_press_window == WindowPlayerSelection &&
            dispatch->refresh.current_window_id == WindowPlayerSelection) {
            dispatch->refresh.current_window_id = WindowFrontMenu;
            dispatch->host->current_window_id = WindowFrontMenu;
            dispatch->host->graphics.redraw_requested = 1;
            dispatch->menu_focused_button = 0;
            dispatch->input.mouse_right_went_up = 0;
            dispatch->input.video_input_flag_b = 0;
        }
    }
}

void pharaoh_windows_startup_dispatch_character(
    PharaohWindowsStartupDispatch *dispatch, WPARAM character)
{
    char *const name = dispatch->player_selection.player_name;
    size_t length;

    if (dispatch->refresh.current_window_id != WindowNameInput) return;
    if (character == '\r') {
        accept_new_family(dispatch);
        return;
    }
    length = strlen(name);
    if (character == '\b') {
        if (length != 0) name[length - 1] = '\0';
    } else if (character >= 0x20 && character <= 0x7e &&
            length + 1 < PHARAOH_PLAYER_NAME_CAPACITY) {
        name[length] = (char)character;
        name[length + 1] = '\0';
    } else {
        return;
    }
    dispatch->host->graphics.redraw_requested = 1;
}

void pharaoh_windows_startup_dispatch_escape(
    PharaohWindowsStartupDispatch *dispatch)
{
    if (dispatch == NULL || dispatch->exit_message_box_active != 0) return;
    /* Native window procedure handles VK_ESCAPE before window dispatch and
       always opens the group 5 entries 0/1 quit confirmation. */
    front_menu_confirm_exit(dispatch);
}

/* The view cells 0x00D3B56C/0x00D3B568/0x00D3B574/0x00D3B570 the speech
   screen centres before its draw; the menu sprite path draws without them. */
static struct {
    int32_t x, y, width, height;
} intermezzo_view;

static void intermezzo_draw_image(void *user_data, int32_t image, int32_t x,
    int32_t y)
{
    pharaoh_windows_startup_host_draw_image(user_data, image, x, y);
}

static void intermezzo_play_speech(void *user_data, const char *file)
{
    (void)pharaoh_windows_startup_host_play_mission_speech(user_data, file);
}

static PharaohWindowsMissionMusicCells intermezzo_music_cells(
    PharaohWindowsStartupDispatch *dispatch)
{
    if (dispatch->mission_runtime != NULL) {
        return pharaoh_windows_mission_runtime_music_cells(
            dispatch->mission_runtime);
    }
    return (PharaohWindowsMissionMusicCells){
        &dispatch->intermezzo_music_fade, &dispatch->intermezzo_speech_fade,
        &dispatch->intermezzo_special_music };
}

/* Window 4. Its background in 0x004D71C0 is the speech screen 0x0041A850
   while a redraw is due: the mission backdrop of the timed start's value
   (0 briefing, 1 still, 2 victory) and the mission speech. The foreground
   0x004D75D0 draws nothing for it; the frame tail of 0x004D6B60 steps the
   music and speech fades 0x0053B6F0. */
static void intermezzo_frame(PharaohWindowsStartupDispatch *dispatch)
{
    enum { MISSION_BACKDROP_GROUP = 18 }; /* 0x00F55C44 */
    PharaohWindowsStartupHost *const host = dispatch->host;
    const PharaohWindowsMissionMusicCells music =
        intermezzo_music_cells(dispatch);
    if (host->graphics.redraw_requested != 0) {
        int32_t screen_kind;
        const int32_t backdrop =
            (int32_t)host->sprite_tags[MISSION_BACKDROP_GROUP].image_index;
        memcpy(&screen_kind, pharaoh_windows_timed_window_value(),
            sizeof screen_kind);
        const PharaohMissionSpeechScreenContext context = {
            .screen_width = &host->graphics.render_width,
            .screen_height = &host->graphics.render_height,
            .view_width = &intermezzo_view.width,
            .view_height = &intermezzo_view.height,
            .view_x = &intermezzo_view.x, .view_y = &intermezzo_view.y,
            .screen_kind = &screen_kind,
            .speech_disabled = &host->settings.is_custom_scenario,
            .mission_id = &host->settings.mission_id,
            .classic_campaign = &host->settings.classical_names,
            .background_image = &backdrop,
            .speech_started = music.music_fade,
            .speech_pending = music.special_music,
            .redraw = &host->graphics.redraw_requested,
            .intro_files = pharaoh_mission_intro_speech_files,
            .intro_classic_files = pharaoh_mission_intro_classic_speech_files,
            .victory_files = pharaoh_mission_victory_speech_files,
            .victory_classic_files =
                pharaoh_mission_victory_classic_speech_files
        };
        const PharaohMissionSpeechScreenOperations operations = {
            host, intermezzo_draw_image, intermezzo_play_speech };
        pharaoh_mission_speech_screen_draw(&context, &operations);
        host->graphics.redraw_requested = 0;
    }
    {
        const PharaohSoundStreamFadeContext fade = {
            &host->sound.state, &host->sound.stream_operations,
            &host->sound.ready, music.music_fade, music.speech_fade };
        if (*music.music_fade != 0) pharaoh_sound_stream_fade_down(&fade, 0);
        if (*music.speech_fade != 0) pharaoh_sound_stream_fade_down(&fade, 1);
    }
}

/* The windows 0x37..0x3A of 0x004D8310: a right release (0x00E38DF8) or a
   left press (0x00E38E03) turns the first picture to the second, makes the
   second and the third quit (0x00D3B43D, which the main loop 0x00414377
   turns into WM_CLOSE) and returns the notice to the front menu. No native
   code enters these windows; their backgrounds draw while a redraw is due
   and the foreground 0x004D75D0 draws nothing for them. */
static void end_picture_frame(PharaohWindowsStartupDispatch *dispatch)
{
    PharaohWindowsStartupHost *const host = dispatch->host;
    const PharaohMouseUpdateState *const mouse = &dispatch->game_input.mouse;
    uint8_t *const window = &dispatch->refresh.current_window_id;
    if (host->graphics.redraw_requested != 0)
        pharaoh_windows_startup_host_draw_end_picture(host, *window);
    if (mouse->right_button_released != 0 || mouse->left_button_pressed != 0) {
        if (*window == WindowEndPicture1) *window = WindowEndPicture2;
        else if (*window == WindowEndNotice) *window = WindowFrontMenu;
        else (void)PostMessageA((HWND)host->window_startup.window.window, WM_CLOSE, 0, 0);
        host->graphics.redraw_requested = 1;
    }
    host->current_window_id = *window;
    dispatch->left_pressed_this_frame = 0;
    dispatch->input.mouse_left_went_up = 0;
    dispatch->input.mouse_right_went_up = 0;
    pharaoh_graphics_refresh_screen(&dispatch->refresh,
        &dispatch->refresh_operations, 0);
}

static void bind_campaign_hooks(PharaohWindowsStartupDispatch *dispatch)
{
    const PharaohWindowsMissionCampaignHooks hooks = {
        dispatch, mission_choice_store_records, mission_choice_begin_briefing };
    pharaoh_windows_mission_runtime_bind_campaign_hooks(
        dispatch->mission_runtime, &hooks);
}

void pharaoh_windows_startup_dispatch_frame(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    /* One line per window change, so a scripted run reads as a window trace
       instead of a sequence of screenshots. Logged at the top of the frame
       because several window branches return before its end. */
    if (dispatch->traced_window != dispatch->refresh.current_window_id) {
        char line[96];
        (void)snprintf(line, sizeof(line), "LostTomb: window %u -> %u\n",
            (unsigned)dispatch->traced_window,
            (unsigned)dispatch->refresh.current_window_id);
        dispatch->traced_window = dispatch->refresh.current_window_id;
        pharaoh_windows_diagnostic_log(line);
    }
    if (dispatch->mission_runtime_release_pending != 0) {
        dispatch->mission_runtime_release_pending = 0;
        pharaoh_windows_mission_runtime_destroy(dispatch->mission_runtime);
        dispatch->mission_runtime = NULL;
    }
    sync_hailstorm_countdown(dispatch);
    PharaohSmackerWindowVideoState *const video = dispatch->transition.video;
    const uint8_t previous_window = dispatch->refresh.current_window_id;
    const int32_t previous_video_target = video->return_window_id;
    if(video->playback_active==0&&dispatch->host->video_transition_active==0){
        if(pharaoh_windows_game_input_update(&dispatch->game_input,dispatch->host)!=
            PHARAOH_MOUSE_UPDATE_COMPLETE){
            RaiseException(EXCEPTION_INT_DIVIDE_BY_ZERO,0,0,NULL);
            return;
        }
        dispatch->input.mouse_x=dispatch->game_input.mouse.logical_x;
        dispatch->input.mouse_y=dispatch->game_input.mouse.logical_y;
        /* Diagnostic-only: the scripted mouse writes the native cells, never
           Win32 messages, so the dispatch's own press latches would never move
           and the startup windows (0x0d among them) could not be driven. Take
           the same edges from the native cells the script does write. */
        if(pharaoh_windows_game_input_diagnostic_mouse_active()!=0) {
            const PharaohMouseUpdateState *const m=&dispatch->game_input.mouse;
            if(m->left_button_pressed!=0) {
                dispatch->left_press_active=1;
                dispatch->left_press_window=dispatch->refresh.current_window_id;
                dispatch->left_pressed_this_frame=1;
            }
            if(m->right_button_pressed!=0) {
                dispatch->right_press_active=1;
                dispatch->right_press_window=dispatch->refresh.current_window_id;
            }
            if(m->left_button_released!=0) {
                if(dispatch->left_press_active!=0) dispatch->input.mouse_left_went_up=1;
                dispatch->left_press_active=0;
            }
            if(m->right_button_released!=0) {
                if(dispatch->right_press_active!=0) dispatch->input.mouse_right_went_up=1;
                dispatch->right_press_active=0;
            }
        }
    }
    /* The display-mode confirmation opened by F8/F9 or the Options rows,
       in or out of a mission. */
    if (dispatch->refresh.current_window_id == WindowDisplayConfirm) {
        pharaoh_windows_display_mode_confirmation_frame(dispatch->host,
            dispatch->input.mouse_x, dispatch->input.mouse_y,
            (uint8_t)(dispatch->left_pressed_this_frame != 0 &&
                dispatch->left_press_window == WindowDisplayConfirm),
            dispatch->game_input.mouse.right_button_pressed);
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id >= WindowEndPicture1 &&
        dispatch->refresh.current_window_id <= WindowEndNotice) {
        end_picture_frame(dispatch);
        return;
    }
    /* Windows 3 (menu dropdown), 6 (build panel), 8 (overlay menu), 7 (advisors), 0x11 (message
       list), 0x2A (labor priority) and 0x55 (cheat prompt) run the same mission frame so their own
       branches receive input. The unit command windows 0x1E, 0x1F, 0x20 and 0x49 draw the city
       0x0051E990 like window 1 (0x004D71C0) and take their input in 0x004D8310's command
       branches, which the mission frame runs for them. */
    if ((dispatch->refresh.current_window_id == WindowCity ||
        dispatch->refresh.current_window_id == WindowLegionCommand ||
        dispatch->refresh.current_window_id == WindowTransportCommand ||
        dispatch->refresh.current_window_id == WindowWarshipCommand ||
        dispatch->refresh.current_window_id == WindowFortLegionCommand ||
        dispatch->refresh.current_window_id == WindowCheatInput ||
        dispatch->refresh.current_window_id == WindowCitySidebarSlide ||
        dispatch->refresh.current_window_id == WindowCityTopMenu ||
        dispatch->refresh.current_window_id == WindowCityBuildMenu ||
        dispatch->refresh.current_window_id == WindowCityOverlayMenu ||
        dispatch->refresh.current_window_id == WindowAdvisors ||
        dispatch->refresh.current_window_id == WindowBuildingInfo ||
        dispatch->refresh.current_window_id == WindowMessageList ||
        pharaoh_windows_city_ui_owns_option_window(
            dispatch->refresh.current_window_id) ||
        (dispatch->host->editor_flag_605a3c != 0 &&
            pharaoh_windows_city_ui_owns_editor_window(dispatch->refresh.current_window_id)) ||
        pharaoh_windows_advisors_owns_window(dispatch->refresh.current_window_id)) &&
        dispatch->mission_runtime != NULL) {
        /* The File rows reach the saved-game dialog through this host; the
           city UI exists only once the first game frame has run. */
        pharaoh_windows_city_ui_bind_file_dialog_hook(dispatch->host,
            open_file_dialog_hook, dispatch);
        pharaoh_windows_city_ui_bind_replay_hook(dispatch->host,
            mission_replay_hook, dispatch);
        bind_restart_hooks(dispatch);
        if(pharaoh_windows_mission_runtime_game_frame(dispatch->mission_runtime,
            dispatch->input.mouse_x,dispatch->input.mouse_y,
            dispatch->game_input.mouse.left_button_pressed,dispatch->game_input.mouse.right_button_pressed)!=0) {
            sync_hailstorm_countdown(dispatch);
            pharaoh_graphics_refresh_screen(&dispatch->refresh,
                &dispatch->refresh_operations,0);
        }
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        return;
    }
    /* Window-zero drawing and hover; the full menu action chain remains a
       separate owner and is not replaced with invented campaign behavior. */
    /* Window 4 (0x0041AA60): wait for the deadline or a right release, then
       open the stored window; nothing is drawn meanwhile. */
    if (dispatch->refresh.current_window_id == WindowTimedTransition) intermezzo_frame(dispatch);
    if (dispatch->refresh.current_window_id == WindowTimedTransition && dispatch->mission_runtime != NULL) {
        pharaoh_windows_timed_window_frame(&dispatch->refresh.current_window_id,
            &dispatch->host->graphics.redraw_requested,
            dispatch->game_input.mouse.right_button_released);
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    /* Window 0x34, the mission choice after a won mission or the briefing's
       back button, with the mission runtime that holds its button tables. */
    if (dispatch->refresh.current_window_id == WindowMissionChoice &&
        dispatch->mission_runtime != NULL) {
        bind_campaign_hooks(dispatch);
        pharaoh_windows_mission_runtime_mission_choice(dispatch->mission_runtime,
            dispatch->input.mouse_x, dispatch->input.mouse_y,
            dispatch->left_press_window == WindowMissionChoice ?
                dispatch->left_pressed_this_frame : 0,
            dispatch->input.mouse_left_went_up, dispatch->left_press_active);
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    /* The ankh's mission review 0x3B shares the briefing owner. */
    if (dispatch->refresh.current_window_id == WindowMissionBriefingAlt &&
        dispatch->mission_runtime != NULL) {
        pharaoh_windows_mission_runtime_briefing(dispatch->mission_runtime,
            dispatch->input.mouse_x, dispatch->input.mouse_y,
            dispatch->left_press_window == WindowMissionBriefingAlt ?
                dispatch->left_pressed_this_frame : 0,
            dispatch->mouse_button_state == 0xf3, dispatch->left_press_active);
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh, &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowMissionBriefing) {
        if (dispatch->mission_runtime == NULL) {
            static int32_t create_reported;
            dispatch->mission_runtime = pharaoh_windows_mission_runtime_create(
                dispatch->host, &dispatch->briefing,
                &dispatch->refresh.current_window_id);
            if (create_reported == 0) {
                create_reported = 1;
                pharaoh_windows_diagnostic_log(dispatch->mission_runtime != NULL ?
                    "LostTomb: briefing runtime created\n" :
                    "LostTomb: briefing runtime create failed\n");
            }
        }
        if (dispatch->mission_runtime != NULL) {
            /* The File rows reach the saved-game dialog through this host. */
            pharaoh_windows_city_ui_bind_file_dialog_hook(dispatch->host,
                open_file_dialog_hook, dispatch);
            pharaoh_windows_city_ui_bind_replay_hook(dispatch->host,
                mission_replay_hook, dispatch);
            bind_restart_hooks(dispatch);
            pharaoh_windows_mission_runtime_briefing(dispatch->mission_runtime,
                dispatch->input.mouse_x, dispatch->input.mouse_y,
                dispatch->left_press_window == WindowMissionBriefing ? dispatch->left_pressed_this_frame : 0,
                dispatch->mouse_button_state == 0xf3,
                dispatch->left_press_active);
        }
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        if (dispatch->refresh.current_window_id == WindowMissionBriefing) {
            pharaoh_graphics_refresh_screen(&dispatch->refresh,
                &dispatch->refresh_operations, 0);
        }
        return;
    }
    if (dispatch->refresh.current_window_id == WindowFrontMenu) {
        pharaoh_windows_sound_menu_music(&dispatch->host->sound,
            dispatch->host->settings.sound_music_enabled,
            dispatch->host->settings.sound_music_volume);
        PharaohGenericButtonFocusState focus = { 0 };
        const int32_t focused = pharaoh_generic_rects_get_focus(
            (dispatch->host->graphics.render_width - 640) / 2,
            (dispatch->host->graphics.render_height - 480) / 2,
            pharaoh_front_menu_rects, PHARAOH_MENU_BUTTON_COUNT,
            dispatch->input.mouse_x, dispatch->input.mouse_y, &focus);
        if (focused != dispatch->menu_focused_button ||
            dispatch->host->graphics.redraw_requested != 0) {
            pharaoh_windows_startup_host_draw_boot_background(dispatch->host, 0);
            pharaoh_windows_startup_host_draw_boot_foreground(dispatch->host, focused);
            dispatch->menu_focused_button = focused;
        }
        if (focused > 0 && dispatch->left_pressed_this_frame != 0 &&
                dispatch->left_press_window == WindowFrontMenu) {
            dispatch_front_menu_action(dispatch, focused - 1);
        }
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowPopup) {
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        int32_t focused = 0;
        int32_t accepted = 0;

        if (dispatch->input.mouse_x >= origin_x + 336 &&
            dispatch->input.mouse_x < origin_x + 370 &&
            dispatch->input.mouse_y >= origin_y + 180 &&
            dispatch->input.mouse_y < origin_y + 214) {
            focused = 1;
        } else if (dispatch->family_message_button_count == 2 &&
            dispatch->input.mouse_x >= origin_x + 272 &&
            dispatch->input.mouse_x < origin_x + 306 &&
            dispatch->input.mouse_y >= origin_y + 180 &&
            dispatch->input.mouse_y < origin_y + 214) {
            focused = 2;
        }
        pharaoh_windows_startup_host_draw_family_message(dispatch->host,
            dispatch->family_message_text_entry,
            dispatch->family_message_button_count, focused);
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowPopup && focused != 0) {
            const uint8_t action = dispatch->family_message_action;
            accepted = focused == 1;
            dispatch->refresh.current_window_id =
                dispatch->family_message_previous_window;
            dispatch->host->current_window_id =
                dispatch->family_message_previous_window;
            if (action == FAMILY_MESSAGE_DELETE) {
                if (accepted != 0) delete_selected_family(dispatch);
                else reload_family_registry(dispatch,
                    dispatch->family_message_previous_profile);
            } else if (action == FAMILY_MESSAGE_DUPLICATE) {
                begin_new_family(dispatch);
            }
            dispatch->host->graphics.redraw_requested = 1;
        }
        dispatch->family_message_focused_button = (uint8_t)focused;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowMainMenu) {
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        PharaohGenericButtonFocusState focus_state = { 0 };
        if (dispatch->input.mouse_right_went_up != 0 &&
            dispatch->right_press_window == WindowMainMenu) {
            front_menu_open_player_selection(dispatch);
            dispatch->input.mouse_right_went_up = 0;
            dispatch->input.video_input_flag_b = 0;
            dispatch->host->graphics.redraw_requested = 1;
            return;
        }
        const int32_t focused = pharaoh_generic_rects_get_focus(
            origin_x, origin_y, pharaoh_game_menu_rects,
            PHARAOH_MENU_BUTTON_COUNT, dispatch->input.mouse_x,
            dispatch->input.mouse_y, &focus_state);
        if (focused != dispatch->main_menu_focused_button ||
            dispatch->host->graphics.redraw_requested != 0) {
            pharaoh_windows_startup_host_draw_main_menu(dispatch->host,
                &dispatch->main_menu_window,
                dispatch->player_selection.player_name, focused);
            dispatch->main_menu_focused_button = focused;
        }
        if (focused > 0 && dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMainMenu) {
            dispatch_main_menu_action(dispatch, focused - 1);
        }
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        if (dispatch->refresh.current_window_id == WindowMainMenu) {
            pharaoh_graphics_refresh_screen(&dispatch->refresh,
                &dispatch->refresh_operations, 0);
            return;
        }
    }
    if (dispatch->refresh.current_window_id == WindowFileDialog) {
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        PharaohGenericButtonFocusState focus_state = { 0 };
        const int32_t focused = pharaoh_generic_rects_get_focus(
            origin_x, origin_y, saved_game_row_rects, 12,
            dispatch->input.mouse_x, dispatch->input.mouse_y, &focus_state);

        int32_t buttons_handled = 0;

        /* 0x00532340 is the window's foreground, drawn every frame like the
           native one, which also blinks the caret 0x00537140; 0x007056C8 is
           the hovered row it highlights. */
        dispatch->file_dialog_focus_7056c8 = focused;
        pharaoh_windows_startup_host_draw_saved_game_list(dispatch->host,
            &dispatch->saved_game_files,
            dispatch->saved_game_first_visible, focused,
            (int32_t)dispatch->file_dialog_mode,
            &dispatch->saved_game_error_countdown,
            (const char *)(const void *)dispatch->file_dialog_name,
            dispatch->file_dialog_buttons,
            (int32_t)dispatch->saved_game_slot_6059ec);
        if (dispatch->input.mouse_right_went_up != 0 &&
            dispatch->right_press_window == WindowFileDialog) {
            dispatch->refresh.current_window_id =
                (uint8_t)dispatch->menu_load_return_window;
            dispatch->host->current_window_id =
                dispatch->refresh.current_window_id;
            dispatch->host->graphics.redraw_requested = 1;
        } else if (focused > 0 && dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowFileDialog) {
            /* The row callback 0x00402A80 copies the name into the field
               0x00E37100 and puts the caret at its end, which is what the
               OK 0x00402720 then reads. */
            dispatch->host->button_parameter = focused - 1;
            pharaoh_load_save_select_row(&dispatch->load_save);
            dispatch->host->graphics.redraw_requested = 1;
        } else {
            /* 0x00425990 over the table 0x005C79F0: hover, the pressed
               image and the callbacks 0x00402720 (cancel/accept) and
               0x00402980 (up/down). The trigger after the table is the first
               record of 0x005C7A80, 4. */
            PharaohImageButtonInputState *const input =
                &dispatch->file_dialog_button_input;
            input->cursor_x = dispatch->input.mouse_x;
            input->cursor_y = dispatch->input.mouse_y;
            input->left_pressed = (uint8_t)(dispatch->left_pressed_this_frame != 0 &&
                dispatch->left_press_window == WindowFileDialog);
            input->right_pressed = 0;
            input->left_down = (uint8_t)(dispatch->left_press_active != 0);
            input->user_data = dispatch;
            input->dispatch = file_dialog_button_action;
            buttons_handled = pharaoh_image_buttons_handle_mouse(origin_x,
                origin_y, dispatch->file_dialog_buttons, 4, 4, input);
            if (input->redraw_requested != 0) {
                input->redraw_requested = 0;
                dispatch->host->graphics.redraw_requested = 1;
            }
        }
        /* 0x004D8310 also confirms when the name field reports Return on the
           shared 0x00E20998 cell, with the parameter forced to 1. */
        if (*dispatch->host->text_input.return_pressed != 0) {
            *dispatch->host->text_input.return_pressed = 0;
            file_dialog_confirm(dispatch, 1);
        }
        if (buttons_handled == 0 &&
            dispatch->left_press_window == WindowFileDialog &&
            pharaoh_load_dialog_drag_scrollbar(
                dispatch->left_press_active, dispatch->input.mouse_x,
                dispatch->input.mouse_y, origin_x, origin_y,
                dispatch->saved_game_files.count,
                &dispatch->saved_game_first_visible) != 0) {
            dispatch->host->graphics.redraw_requested = 1;
        }
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        if (dispatch->refresh.current_window_id == WindowFileDialog) {
            pharaoh_graphics_refresh_screen(&dispatch->refresh,
                &dispatch->refresh_operations, 0);
            return;
        }
    }
    if (dispatch->refresh.current_window_id == WindowMapFileDialog &&
        map_dialog_name(dispatch) != NULL) {
        /* 0x004D8310 window 16: field 4 0x004CC500 each frame, Return as the
           OK 0x004099B0 with parameter 1, a right press back to the city,
           the rows 0x005C3118 (0x00402A80), the image buttons 0x005C7A80
           and otherwise the list slider 0x004029D0. */
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        PharaohGenericButtonFocusState focus_state = { 0 };
        PharaohTextInputState *const text = &dispatch->host->text_input;
        int32_t buttons_handled = 0;
        int32_t focused;

        pharaoh_text_input_activate(text, PHARAOH_STARTUP_TEXT_FIELD_MAP_NAME);
        if (*text->return_pressed != 0) {
            *text->return_pressed = 0;
            map_dialog_accept(dispatch, 1);
        }
        focused = pharaoh_generic_rects_get_focus(origin_x, origin_y,
            saved_game_row_rects, 12, dispatch->input.mouse_x,
            dispatch->input.mouse_y, &focus_state);
        dispatch->file_dialog_focus_7056c8 = focused;
        if (dispatch->refresh.current_window_id != WindowMapFileDialog) {
            /* The OK closed the dialog. */
        } else if (dispatch->game_input.mouse.right_button_pressed != 0) {
            dispatch->refresh.current_window_id = WindowCity;
            dispatch->host->graphics.redraw_requested = 1;
        } else if (focused > 0 && dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapFileDialog) {
            dispatch->host->button_parameter = focused - 1;
            pharaoh_load_save_select_row(&dispatch->load_save);
            dispatch->host->graphics.redraw_requested = 1;
        } else {
            PharaohImageButtonInputState *const input =
                &dispatch->file_dialog_button_input;
            input->cursor_x = dispatch->input.mouse_x;
            input->cursor_y = dispatch->input.mouse_y;
            input->left_pressed = (uint8_t)(dispatch->left_pressed_this_frame != 0 &&
                dispatch->left_press_window == WindowMapFileDialog);
            input->right_pressed = 0;
            input->left_down = (uint8_t)(dispatch->left_press_active != 0);
            input->user_data = dispatch;
            input->dispatch = map_dialog_button_action;
            buttons_handled = pharaoh_image_buttons_handle_mouse(origin_x,
                origin_y, dispatch->map_dialog_buttons, 4, 4, input);
            if (input->redraw_requested != 0) {
                input->redraw_requested = 0;
                dispatch->host->graphics.redraw_requested = 1;
            }
            if (buttons_handled == 0 &&
                dispatch->left_press_window == WindowMapFileDialog &&
                pharaoh_load_dialog_drag_scrollbar(
                    dispatch->left_press_active, dispatch->input.mouse_x,
                    dispatch->input.mouse_y, origin_x, origin_y,
                    dispatch->saved_game_files.count,
                    &dispatch->saved_game_first_visible) != 0) {
                dispatch->host->graphics.redraw_requested = 1;
            }
        }
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        if (dispatch->refresh.current_window_id == WindowMapFileDialog) {
            /* 0x005325F0 over the frozen city frame. */
            pharaoh_windows_startup_host_draw_map_file_list(dispatch->host,
                &dispatch->saved_game_files,
                dispatch->saved_game_first_visible, focused,
                (int32_t)dispatch->file_dialog_mode,
                &dispatch->saved_game_error_countdown,
                map_dialog_name(dispatch), dispatch->map_dialog_buttons,
                (int32_t)dispatch->saved_game_slot_6059ec);
            pharaoh_graphics_refresh_screen(&dispatch->refresh,
                &dispatch->refresh_operations, 0);
            return;
        }
    }
    if (dispatch->refresh.current_window_id == WindowNameInput) {
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        const int32_t list_button_focused =
            dispatch->input.mouse_x >= origin_x + 352 &&
            dispatch->input.mouse_x < origin_x + 377 &&
            dispatch->input.mouse_y >= origin_y + 246 &&
            dispatch->input.mouse_y < origin_y + 271;
        const int32_t accept_button_focused =
            dispatch->input.mouse_x >= origin_x + 464 &&
            dispatch->input.mouse_x < origin_x + 498 &&
            dispatch->input.mouse_y >= origin_y + 249 &&
            dispatch->input.mouse_y < origin_y + 283;
        const int32_t focused_button = list_button_focused != 0 ? 1 :
            accept_button_focused != 0 ? 2 : 0;

        if (dispatch->input.mouse_right_went_up != 0 &&
            dispatch->right_press_window == WindowNameInput) {
            front_menu_open_player_selection(dispatch);
        } else if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowNameInput) {
            if (list_button_focused != 0) {
                pharaoh_player_name_choices_open(
                    &dispatch->refresh.current_window_id,
                    &dispatch->host->graphics.redraw_requested);
                dispatch->host->current_window_id =
                    dispatch->refresh.current_window_id;
            } else if (accept_button_focused != 0) {
                accept_new_family(dispatch);
            }
        }

        if (dispatch->refresh.current_window_id != WindowNameInput) {
            dispatch->left_pressed_this_frame = 0;
            dispatch->input.mouse_left_went_up = 0;
            dispatch->input.mouse_right_went_up = 0;
            return;
        }

        /* Native foreground 0x00520B90 runs each frame so 0x00537140 can
           animate the edit caret. */
        pharaoh_windows_startup_host_draw_player_name_input(
            dispatch->host, &dispatch->player_selection,
            focused_button);
        dispatch->player_selection_focused_button = focused_button;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowCampaignMenu) {
        static const int16_t period_buttons[9][4] = {
            { 20, 291, 164, 316 }, { 20, 321, 164, 346 },
            { 172, 261, 316, 286 }, { 172, 291, 316, 316 },
            { 172, 321, 316, 346 }, { 20, 391, 164, 416 },
            { 20, 421, 164, 446 }, { 172, 391, 316, 416 },
            { 172, 421, 316, 446 }
        };
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        const int32_t selected = (int32_t)dispatch->menu_field_7027ac;
        const int32_t latest = (int32_t)dispatch->menu_field_7027b0;
        const int32_t mode = (int32_t)dispatch->menu_campaign_mode_6fdc98;
        const int32_t image_button_count =
            pharaoh_campaign_menu_image_button_count(
                (uint32_t)mode, (uint32_t)selected, (uint32_t)latest);
        const int32_t selected_enabled =
            pharaoh_campaign_menu_period_valid(selected) &&
            image_button_count != 0;
        int32_t focused = 0;

        for (int32_t index = 0; index < 9; ++index) {
            if (dispatch->input.mouse_x >= origin_x + period_buttons[index][0] &&
                dispatch->input.mouse_x < origin_x + period_buttons[index][2] &&
                dispatch->input.mouse_y >= origin_y + period_buttons[index][1] &&
                dispatch->input.mouse_y < origin_y + period_buttons[index][3]) {
                focused = index + 1;
                break;
            }
        }
        if (mode == 1 &&
            dispatch->input.mouse_x >= origin_x + 32 &&
            dispatch->input.mouse_x < origin_x + 192 &&
            dispatch->input.mouse_y >= origin_y + 208 &&
            dispatch->input.mouse_y < origin_y + 233) {
            focused = 10;
        } else if (mode == 1 &&
            dispatch->input.mouse_x >= origin_x + 195 &&
            dispatch->input.mouse_x < origin_x + 288 &&
            dispatch->input.mouse_y >= origin_y + 208 &&
            dispatch->input.mouse_y < origin_y + 233) {
            focused = 11;
        } else if (selected_enabled &&
            dispatch->input.mouse_x >= origin_x + 600 &&
            dispatch->input.mouse_x < origin_x + 627 &&
            dispatch->input.mouse_y >= origin_y + 440 &&
            dispatch->input.mouse_y < origin_y + 467) {
            focused = 12;
        } else if (selected_enabled && mode == 1 &&
            dispatch->input.mouse_x >= origin_x + 335 &&
            dispatch->input.mouse_x < origin_x + 362 &&
            dispatch->input.mouse_y >= origin_y + 440 &&
            dispatch->input.mouse_y < origin_y + 467) {
            focused = 13;
        }
        if (focused != dispatch->campaign_menu_focused_button) {
            dispatch->campaign_menu_focused_button = focused;
            dispatch->host->graphics.redraw_requested = 1;
        }
        if (dispatch->input.mouse_right_went_up != 0 &&
            dispatch->right_press_window == WindowCampaignMenu &&
            (mode == 1 || latest == 0)) {
            open_selected_player_menu(dispatch);
            dispatch->host->graphics.redraw_requested = 1;
        } else if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowCampaignMenu) {
            if (focused >= 1 && focused <= 9) {
                PharaohCampaignMenuState state =
                    campaign_menu_state(dispatch);
                pharaoh_campaign_menu_select_period(&state,
                    (uint32_t)(focused - 1));
            } else if (focused == 10 && mode == 1) {
                PharaohCampaignMenuState state =
                    campaign_menu_state(dispatch);
                const PharaohCampaignMenuOperations operations = {
                    dispatch, main_menu_open_map_selection,
                    campaign_menu_play_video,
                    campaign_menu_start_campaign,
                    campaign_menu_begin_briefing
                };
                (void)pharaoh_campaign_menu_open_individual_missions(
                    &state, &operations);
            } else if (focused == 12 && selected_enabled) {
                PharaohCampaignMenuState state =
                    campaign_menu_state(dispatch);
                const PharaohCampaignMenuOperations operations = {
                    dispatch, main_menu_open_map_selection,
                    campaign_menu_play_video,
                    campaign_menu_start_campaign,
                    campaign_menu_begin_briefing
                };
                pharaoh_campaign_menu_start_selected(&state, &operations);
            } else if (focused == 13 && mode == 1) {
                map_selection_back(dispatch);
            }
        }
        if (dispatch->refresh.current_window_id == WindowCampaignMenu &&
            dispatch->host->graphics.redraw_requested != 0) {
            pharaoh_windows_startup_host_draw_campaign_menu(dispatch->host,
                dispatch->player_selection.player_name,
                (int32_t)dispatch->menu_field_7027ac,
                (int32_t)dispatch->menu_field_7027b0,
                (int32_t)dispatch->menu_campaign_mode_6fdc98,
                dispatch->campaign_menu_focused_button);
        }
        dispatch->host->current_window_id =
            dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowNameList) {
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        const int32_t panel_x = origin_x + 110;
        const int32_t panel_y = origin_y + 30;
        int32_t focused = 0;

        for (int32_t index = 0; index < 42 && focused == 0; ++index) {
            const int32_t column = index >= 21;
            const int32_t row = index - column * 21;
            const int32_t left = panel_x + (column != 0 ? 230 : 5);
            const int32_t top = panel_y + 14 + row * 20;
            if (dispatch->input.mouse_x >= left &&
                dispatch->input.mouse_x < left + 96 &&
                dispatch->input.mouse_y >= top &&
                dispatch->input.mouse_y < top + 18) {
                focused = index + 1;
            }
        }
        if (focused == 0 && dispatch->input.mouse_x >= panel_x + 325 &&
            dispatch->input.mouse_x < panel_x + 400 &&
            dispatch->input.mouse_y >= panel_y + 414 &&
            dispatch->input.mouse_y < panel_y + 432) {
            focused = 43;
        }
        if (dispatch->input.mouse_right_went_up != 0 &&
            dispatch->right_press_window == WindowNameList) {
            pharaoh_player_name_choices_close(
                &dispatch->front_menu_action_reset,
                &dispatch->refresh.current_window_id,
                &dispatch->host->graphics.redraw_requested);
            dispatch->host->current_window_id =
                dispatch->refresh.current_window_id;
        } else if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowNameList) {
            if (focused == 43) {
                pharaoh_player_name_choices_close(
                    &dispatch->front_menu_action_reset,
                    &dispatch->refresh.current_window_id,
                    &dispatch->host->graphics.redraw_requested);
                dispatch->host->current_window_id =
                    dispatch->refresh.current_window_id;
            } else if (focused >= 1 && focused <= 42 &&
                focused != 1 && focused != 22) {
                const int32_t choice = focused - 1;
                const char *name;
                pharaoh_text_select(&dispatch->host->text_selection,
                    197, choice);
                name = dispatch->host->text_selection.current;
                if (name != NULL) {
                    (void)strncpy_s(
                        dispatch->player_selection.player_name,
                        PHARAOH_PLAYER_NAME_CAPACITY,
                        name, _TRUNCATE);
                    dispatch->player_selection.selected_name_choice = choice;
                    dispatch->host->graphics.redraw_requested = 1;
                }
            }
        }
        if (dispatch->refresh.current_window_id == WindowNameList) {
            pharaoh_windows_startup_host_draw_player_name_choices(
                dispatch->host, &dispatch->player_selection, focused);
            pharaoh_graphics_refresh_screen(&dispatch->refresh,
                &dispatch->refresh_operations, 0);
        }
        dispatch->player_selection_focused_button = focused;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        return;
    }
    if (dispatch->refresh.current_window_id == WindowPlayerSelection) {
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        PharaohGenericButtonFocusState focus_state = { 0 };
        const int32_t focused = pharaoh_generic_rects_get_focus(
            origin_x, origin_y, player_selection_rects, 16,
            dispatch->input.mouse_x, dispatch->input.mouse_y, &focus_state);
        if (dispatch->input.mouse_right_went_up != 0 &&
            dispatch->right_press_window == WindowPlayerSelection) {
            dispatch->refresh.current_window_id = WindowFrontMenu;
            dispatch->host->current_window_id = WindowFrontMenu;
            dispatch->host->graphics.redraw_requested = 1;
            dispatch->menu_focused_button = 0;
        }
        if (focused != dispatch->player_selection_focused_button ||
            dispatch->host->graphics.redraw_requested != 0) {
            pharaoh_windows_startup_host_draw_player_selection(
                dispatch->host, &dispatch->player_selection, focused);
            dispatch->player_selection_focused_button = focused;
        }
        if (dispatch->left_press_active != 0 &&
            dispatch->left_press_window == WindowPlayerSelection &&
            dispatch->input.mouse_x >= origin_x + 0x1d0 &&
            dispatch->input.mouse_x <= origin_x + 0x1f0 &&
            dispatch->input.mouse_y >= origin_y + 0x91 &&
            dispatch->input.mouse_y <= origin_y + 300 &&
            pharaoh_player_selection_drag_scrollbar(
                &dispatch->player_selection, dispatch->input.mouse_y,
                origin_y) != 0) {
            dispatch->host->graphics.redraw_requested = 1;
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowPlayerSelection) {
            if (dispatch->input.mouse_x >= origin_x + 464 &&
                dispatch->input.mouse_x < origin_x + 498 &&
                dispatch->input.mouse_y >= origin_y + 120 &&
                dispatch->input.mouse_y < origin_y + 154) {
                pharaoh_windows_startup_dispatch_scroll_player_list(dispatch, 0);
            } else if (dispatch->input.mouse_x >= origin_x + 464 &&
                dispatch->input.mouse_x < origin_x + 498 &&
                dispatch->input.mouse_y >= origin_y + 300 &&
                dispatch->input.mouse_y < origin_y + 334) {
                pharaoh_windows_startup_dispatch_scroll_player_list(dispatch, 1);
            } else if (focused >= 1 && focused <= 12) {
                load_clicked_player_profile(dispatch, focused - 1);
            } else if (focused == 13) {
                begin_new_family(dispatch);
            } else if (focused == 14) {
                show_family_message(dispatch, 0x5a, 2,
                    FAMILY_MESSAGE_DELETE);
            } else if (focused == 15) {
                PharaohPlayerProfileActions actions;

                /* Native 0x00516990, through its C translation. */
                player_profile_actions_bind(dispatch, &actions);
                pharaoh_player_profile_open_menu(&actions);
            } else if (focused == 16) {
                /* Native 0x00402BB0 returns to window zero. */
                dispatch->refresh.current_window_id = WindowFrontMenu;
                dispatch->host->current_window_id = WindowFrontMenu;
                dispatch->host->graphics.redraw_requested = 1;
                dispatch->menu_focused_button = 0;
            }
        }
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowMapSelection) {
        const int32_t origin_x =
            (dispatch->host->graphics.render_width - 640) / 2;
        const int32_t origin_y =
            (dispatch->host->graphics.render_height - 480) / 2;
        const int32_t list_top = origin_y +
            (dispatch->custom_map_selection.visible_rows == 13 ? 252 : 220);
        int32_t focused_button = 0;
        int32_t hovered_row = -1;
        const int32_t up_y = origin_y +
            (dispatch->custom_map_selection.visible_rows == 13 ? 247 : 215);
        const int32_t difficulty_visible =
            pharaoh_map_selection_difficulty_buttons_visible(
                *dispatch->menu_selection_flag_605a3c,
                dispatch->custom_map_selection.map_list,
                dispatch->menu_map_mode_704dac);
        if (dispatch->input.mouse_x >= origin_x + 24 &&
            dispatch->input.mouse_x < origin_x + 280 &&
            dispatch->input.mouse_y >= list_top &&
            dispatch->input.mouse_y < list_top +
                dispatch->custom_map_selection.visible_rows * 16) {
            hovered_row = (dispatch->input.mouse_y - list_top) / 16;
            if (dispatch->custom_map_selection.first_visible_file +
                    hovered_row >= dispatch->custom_map_files.count) {
                hovered_row = -1;
            }
        }
        if (dispatch->input.mouse_x >= origin_x + 282 &&
            dispatch->input.mouse_x < origin_x + 316 &&
            dispatch->input.mouse_y >= up_y &&
            dispatch->input.mouse_y < up_y + 34) focused_button = 1;
        else if (dispatch->input.mouse_x >= origin_x + 282 &&
            dispatch->input.mouse_x < origin_x + 316 &&
            dispatch->input.mouse_y >= origin_y + 435 &&
            dispatch->input.mouse_y < origin_y + 469) focused_button = 2;
        else if (dispatch->input.mouse_x >= origin_x + 335 &&
            dispatch->input.mouse_x < origin_x + 362 &&
            dispatch->input.mouse_y >= origin_y + 440 &&
            dispatch->input.mouse_y < origin_y + 467) focused_button = 3;
        else if (pharaoh_map_selection_image_button_count(
                &dispatch->custom_map_selection) == 4 &&
            dispatch->input.mouse_x >= origin_x + 600 &&
            dispatch->input.mouse_x < origin_x + 627 &&
            dispatch->input.mouse_y >= origin_y + 440 &&
            dispatch->input.mouse_y < origin_y + 467) focused_button = 4;
        else if (difficulty_visible != 0 &&
            dispatch->input.mouse_y >= origin_y + 392 &&
            dispatch->input.mouse_y < origin_y + 409 &&
            dispatch->input.mouse_x >= origin_x + 368 &&
            dispatch->input.mouse_x < origin_x + 385) focused_button = 5;
        else if (difficulty_visible != 0 &&
            dispatch->input.mouse_y >= origin_y + 392 &&
            dispatch->input.mouse_y < origin_y + 409 &&
            dispatch->input.mouse_x >= origin_x + 385 &&
            dispatch->input.mouse_x < origin_x + 402) focused_button = 6;
        else if (dispatch->custom_map_selection.map_list == MapSelectionListCampaignMissions &&
            dispatch->input.mouse_x >= origin_x + 350 &&
            dispatch->input.mouse_x < origin_x + 600 &&
            dispatch->input.mouse_y >= origin_y + 410 &&
            dispatch->input.mouse_y < origin_y + 433) focused_button = 9;
        else if (dispatch->custom_map_selection.map_list == MapSelectionListCampaignMissions &&
            dispatch->input.mouse_x >= origin_x + 32 &&
            dispatch->input.mouse_x < origin_x + 192 &&
            dispatch->input.mouse_y >= origin_y + 208 &&
            dispatch->input.mouse_y < origin_y + 233) focused_button = 7;
        else if (dispatch->custom_map_selection.map_list == MapSelectionListCampaignMissions &&
            dispatch->input.mouse_x >= origin_x + 195 &&
            dispatch->input.mouse_x < origin_x + 288 &&
            dispatch->input.mouse_y >= origin_y + 208 &&
            dispatch->input.mouse_y < origin_y + 233) focused_button = 8;
        if (focused_button != dispatch->map_selection_focused_button ||
            hovered_row != dispatch->map_selection_hovered_row) {
            dispatch->map_selection_focused_button = focused_button;
            dispatch->map_selection_hovered_row = hovered_row;
            dispatch->host->graphics.redraw_requested = 1;
        }
        if (dispatch->input.mouse_right_went_up != 0 &&
            dispatch->right_press_window == WindowMapSelection) {
            map_selection_back(dispatch);
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            dispatch->input.mouse_x >= origin_x + 24 &&
            dispatch->input.mouse_x < origin_x + 280 &&
            dispatch->input.mouse_y >= list_top &&
            dispatch->input.mouse_y < list_top +
                dispatch->custom_map_selection.visible_rows * 16) {
            /* A successful row selection requests the redraw itself. */
            map_selection_activate_row(dispatch,
                (dispatch->input.mouse_y - list_top) / 16);
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            dispatch->input.mouse_x >= origin_x + 282 &&
            dispatch->input.mouse_x < origin_x + 316) {
            if (dispatch->input.mouse_y >= up_y &&
                dispatch->input.mouse_y < up_y + 34) {
                pharaoh_windows_startup_dispatch_scroll_map_list(dispatch, 0);
            } else if (dispatch->input.mouse_y >= origin_y + 435 &&
                dispatch->input.mouse_y < origin_y + 469) {
                pharaoh_windows_startup_dispatch_scroll_map_list(dispatch, 1);
            }
        }
        if (dispatch->left_press_active != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            pharaoh_custom_map_selection_drag_scrollbar(
                &dispatch->custom_map_selection, dispatch->input.mouse_x,
                dispatch->input.mouse_y, origin_x, origin_y) != 0) {
            dispatch->host->graphics.redraw_requested = 1;
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            (focused_button == 5 || focused_button == 6)) {
            map_selection_adjust_difficulty_ui(dispatch,
                focused_button == 5);
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            dispatch->custom_map_selection.map_list == MapSelectionListCampaignMissions &&
            dispatch->input.mouse_x >= origin_x + 350 &&
            dispatch->input.mouse_x < origin_x + 600 &&
            dispatch->input.mouse_y >= origin_y + 410 &&
            dispatch->input.mouse_y < origin_y + 433) {
            pharaoh_map_selection_toggle_mode(
                &dispatch->menu_map_mode_704dac,
                &dispatch->host->graphics.redraw_requested);
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            focused_button == 4) {
            map_selection_start(dispatch);
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            focused_button == 8) {
            PharaohCampaignMenuState state = campaign_menu_state(dispatch);
            (void)pharaoh_campaign_menu_open_campaigns(&state);
            dispatch->host->current_window_id = WindowCampaignMenu;
            dispatch->campaign_menu_focused_button = 0;
        }
        if (dispatch->left_pressed_this_frame != 0 &&
            dispatch->left_press_window == WindowMapSelection &&
            dispatch->input.mouse_x >= origin_x + 335 &&
            dispatch->input.mouse_x < origin_x + 362 &&
            dispatch->input.mouse_y >= origin_y + 440 &&
            dispatch->input.mouse_y < origin_y + 467) {
            map_selection_back(dispatch);
        }
        if (dispatch->refresh.current_window_id == WindowMapSelection &&
            dispatch->host->graphics.redraw_requested != 0) {
            pharaoh_windows_startup_host_draw_custom_map_list(dispatch->host,
                dispatch->player_selection.player_name,
                &dispatch->custom_map_selection,
                dispatch->custom_map_selection.map_list == MapSelectionListCampaignMissions,
                *dispatch->menu_selection_flag_605a3c,
                dispatch->menu_map_mode_704dac,
                dispatch->map_selection_focused_button,
                dispatch->map_selection_hovered_row);
        }
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        /* This frame belongs to window 0x3d even when its callback changes
           the active window.  Native input dispatch returns after that
           callback; falling through would dispatch the new window a second
           time with transition-owned input state that is not bound here. */
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowHighScores) {
        const PharaohHighScoresInput input = {
            dispatch->input.mouse_x,
            dispatch->input.mouse_y,
            dispatch->left_pressed_this_frame,
            dispatch->left_press_active,
            dispatch->input.mouse_right_went_up
        };
        if (dispatch->host->graphics.redraw_requested != 0) {
            pharaoh_high_scores_draw_background(&dispatch->high_scores,
                &dispatch->high_scores_operations);
        }
        pharaoh_high_scores_draw_foreground(&dispatch->high_scores,
            &dispatch->high_scores_operations);
        (void)pharaoh_high_scores_handle_input(&dispatch->high_scores, &input);
        dispatch->host->current_window_id = dispatch->refresh.current_window_id;
        dispatch->left_pressed_this_frame = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
        pharaoh_graphics_refresh_screen(&dispatch->refresh,
            &dispatch->refresh_operations, 0);
        return;
    }
    if (dispatch->refresh.current_window_id == WindowLogoScreen &&
        dispatch->host->graphics.redraw_requested != 0) {
        pharaoh_windows_sound_menu_music(&dispatch->host->sound,
            dispatch->host->settings.sound_music_enabled,
            dispatch->host->settings.sound_music_volume);
        pharaoh_windows_startup_host_draw_boot_background(dispatch->host, WindowLogoScreen);
        pharaoh_windows_startup_host_draw_boot_foreground(dispatch->host, 0);
    }
    /* Draw before input, as at 004D6C62/004D6C67. A natural end may select
       the next video, which the input dispatcher starts in this same frame. */
    if (dispatch->refresh.current_window_id == WindowVideo) {
        (void)pharaoh_smacker_video_draw(video, &dispatch->movie_draw);
    }
    if (previous_window != dispatch->refresh.current_window_id) {
        /* A release collected for the movie must not advance the screen
           selected by its natural end in this same frame. */
        dispatch->left_press_active = 0;
        dispatch->right_press_active = 0;
        dispatch->input.mouse_left_went_up = 0;
        dispatch->input.mouse_right_went_up = 0;
        dispatch->input.video_input_flag_a = 0;
        dispatch->input.video_input_flag_b = 0;
    }
    /* 0x00E38DB0/0x00E38DAC are live natively; a display mode change
       follows the bind. */
    dispatch->transition.screen_width = dispatch->host->graphics.screen_width;
    dispatch->transition.screen_height = dispatch->host->graphics.screen_height;
    {
        /* 0x00D3B180 belongs to the city's message dialog while a game is up. */
        const int32_t *const message_video =
            pharaoh_windows_mission_runtime_message_video(dispatch->mission_runtime);
        dispatch->transition.video_dialog_overlay_active =
            message_video != NULL ? message_video : &dispatch->dialog_active;
    }
    pharaoh_startup_window_transition_dispatch(&dispatch->transition);
    dispatch->host->current_window_id = dispatch->refresh.current_window_id;
    if (previous_window != dispatch->refresh.current_window_id ||
        previous_video_target != video->return_window_id) {
        dispatch->left_press_active = 0;
        dispatch->right_press_active = 0;
    }
    if (dispatch->refresh.current_window_id == WindowFrontMenu) {
        pharaoh_windows_startup_host_draw_boot_background(dispatch->host, 0);
        pharaoh_windows_startup_host_draw_boot_foreground(dispatch->host, 0);
    }
    dispatch->input.mouse_left_went_up = 0;
    dispatch->input.mouse_right_went_up = 0;
    dispatch->input.video_input_flag_a = 0;
    dispatch->input.video_input_flag_b = 0;
    dispatch->left_pressed_this_frame = 0;
    pharaoh_graphics_refresh_screen(&dispatch->refresh,
        &dispatch->refresh_operations, 0);
}

void pharaoh_windows_startup_dispatch_diagnostic_open_map_selection(
    PharaohWindowsStartupDispatch *dispatch, int32_t campaign_mode)
{
    /* The callers set 0x00704DB0 and 0x00704DAC (3 custom, 2 campaign). */
    dispatch->custom_map_selection.map_list = campaign_mode != 0;
    dispatch->menu_map_mode_704dac = campaign_mode != 0 ?
        MapSelectionInfoPriorResults : MapSelectionInfoObjectives;
    map_selection_show(dispatch);
}

int32_t pharaoh_windows_startup_dispatch_diagnostic_begin_period(PharaohWindowsStartupDispatch *d)
{
    d->refresh.current_window_id=WindowCampaignMenu;d->host->current_window_id=WindowCampaignMenu;
    d->menu_field_7027ac=0;d->menu_field_7027b0=0;d->menu_campaign_mode_6fdc98=0;
    pharaoh_windows_startup_dispatch_frame(d); /* Real period menu before movie. */
    PharaohCampaignMenuState state=campaign_menu_state(d);
    const PharaohCampaignMenuOperations operations={d,main_menu_open_map_selection,
        campaign_menu_play_video,campaign_menu_start_campaign,campaign_menu_begin_briefing};
    pharaoh_campaign_menu_start_selected(&state,&operations);
    return 1;
}
