#define WIN32_LEAN_AND_MEAN
#include "pharaoh/platform/windows_mission_runtime.h"
#include "pharaoh/ui/window_ids.h"
#include <stdio.h>
#include <windows.h>
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_startup_dispatch.h"
#include "pharaoh/platform/windows_frame_gate.h"
#include "pharaoh/runtime/application_message_loop.h"
#include "pharaoh/runtime/status_log_format.h"
#include "pharaoh/runtime/cursor_selection.h"

#include <stdlib.h>
#include <string.h>

static PharaohWindowsStartupHost startup_host;
static PharaohWindowsStartupDispatch startup_dispatch;
static int32_t dispatcher_bound;
static int32_t idle_blocked;
static int32_t message_loop_active = 1;
static int32_t paused;
static int32_t diagnostic_capture_countdown;
static char diagnostic_capture_path[MAX_PATH];
/* Frames between the game start and the diagnostic capture (default 30).
   LOSTTOMB_DIAGNOSTIC_CAPTURE_DELAY lets scripted input run later. */
static int32_t diagnostic_capture_delay(void)
{
    char text[32];
    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CAPTURE_DELAY",text,sizeof(text));
    if(n==0||n>=sizeof(text)) return 30;
    const long value=strtol(text,NULL,10);
    return value>0?(int32_t)value:30;
}
static int32_t diagnostic_game_navigation;
static int32_t diagnostic_game_frames;
static int32_t diagnostic_period_path;
static uint8_t diagnostic_previous_window=255;

static void *set_game_cursor(void *context, void *cursor)
{
    (void)context;
    return SetCursor((HCURSOR)cursor);
}

static void report_paused(void *user_data)
{
    PharaohWindowsStartupHost *const host = user_data;
    pharaoh_status_log_format("OK: Application paused", NULL, 0,
        &host->log_format_state, &host->log_format_operations);
}

static void dispatch_boot_frame(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    if(diagnostic_game_navigation!=0&&dispatch->refresh.current_window_id==WindowCity){
        ++diagnostic_game_frames;
        dispatch->input.mouse_x=diagnostic_game_navigation==2?0:
            diagnostic_game_navigation==3?startup_host.graphics.render_width-100:startup_host.graphics.render_width/2;
        dispatch->input.mouse_y=diagnostic_game_navigation==3?100:startup_host.graphics.render_height/2;
        if(diagnostic_game_navigation==3) dispatch->left_press_active=(uint8_t)(diagnostic_game_frames==10);
    }
    pharaoh_windows_startup_dispatch_frame(dispatch);
    if(diagnostic_period_path!=0){
        const uint8_t window=dispatch->refresh.current_window_id;
        if(window!=diagnostic_previous_window){
            diagnostic_previous_window=window;
            char path[MAX_PATH];DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_TRANSITIONS",path,sizeof(path));
            if(n>0&&n<sizeof(path)){FILE *out=fopen(path,"ab");if(out!=NULL){fprintf(out,"%u\n",(unsigned)window);fclose(out);}}
        }
        if(window==WindowMissionBriefing&&dispatch->mission_runtime!=NULL){
            char briefing[MAX_PATH];DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_BRIEFING_CAPTURE",briefing,sizeof(briefing));
            if(n>0&&n<sizeof(briefing))(void)pharaoh_windows_startup_host_capture_frame(&startup_host,briefing);
            if(pharaoh_windows_mission_runtime_diagnostic_begin_game(dispatch->mission_runtime)){
                diagnostic_period_path=0;diagnostic_game_navigation=1;startup_host.current_window_id=WindowCity;
                if(diagnostic_capture_path[0]!=0)diagnostic_capture_countdown=diagnostic_capture_delay();
            }
        }
    }
    if (diagnostic_capture_countdown > 0 &&
        --diagnostic_capture_countdown == 0) {
        (void)pharaoh_windows_startup_host_capture_frame(&startup_host,
            diagnostic_capture_path);
        if(diagnostic_game_navigation!=0){
            char state_path[MAX_PATH];
            if(GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_STATE",state_path,sizeof(state_path))>0){
                const PharaohMissionScene *scene=pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime);
                const PharaohCityViewState *view=pharaoh_mission_scene_view(scene)->state;
                FILE *out=fopen(state_path,"wb");
                if(out!=NULL){
                    fprintf(out,"{\"window\":%u,\"scene_status\":%d,\"camera_x\":%d,\"camera_y\":%d,\"scroll_requested\":%u,\"frame_status\":%d,\"surface_bits\":%u}\n",
                        (unsigned)dispatch->refresh.current_window_id,
                        pharaoh_mission_scene_status(scene),view->camera_x,view->camera_y,
                        (unsigned)startup_host.city_scroll_requested,
                        pharaoh_windows_mission_runtime_diagnostic_frame_status(dispatch->mission_runtime),
                        (unsigned)startup_host.game_frame_destination_bits);
                    fclose(out);
                }
            }
        }
        (void)PostMessageA((HWND)startup_host.window_startup.window.window,
            WM_CLOSE, 0, 0);
    }
}

/* Temporary host procedure until native 0x00414CD0 and the frame dispatcher
   have complete typed C owners. */
static LRESULT CALLBACK bootstrap_window_proc(HWND window, UINT message,
    WPARAM wparam, LPARAM lparam)
{
    if (message == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT) {
        const PharaohCursorSelectionOperations cursor_operations = {
            NULL, set_game_cursor };
        pharaoh_cursor_select(&startup_host.window_startup.window,
            &cursor_operations, PHARAOH_CURSOR_SELECTOR_SLOT_00);
        return TRUE;
    }
    if (dispatcher_bound != 0) {
        pharaoh_windows_startup_dispatch_mouse(&startup_dispatch,
            message, lparam);
        if (message == WM_CHAR) {
            pharaoh_windows_startup_dispatch_character(&startup_dispatch,
                wparam);
            return 0;
        }
        if (message == WM_KEYDOWN && wparam == VK_F12) {
            char capture_path[MAX_PATH];
            DWORD length = GetTempPathA(MAX_PATH, capture_path);
            if (length > 0 && length < MAX_PATH - 20) {
                (void)lstrcatA(capture_path, "LostTomb-ui.bmp");
                (void)pharaoh_windows_startup_host_capture_frame(
                    &startup_host, capture_path);
            }
            return 0;
        }
        if (message == WM_KEYDOWN && wparam == VK_ESCAPE) {
            pharaoh_windows_startup_dispatch_escape(&startup_dispatch);
            return 0;
        }
    }
    if (message == WM_SIZE) {
        idle_blocked = wparam == SIZE_MINIMIZED;
    }
    if (message == WM_CLOSE) {
        startup_host.shutdown_requested = 1;
        (void)DestroyWindow(window);
        /* A failed/delayed destruction must not leave the Miles stream and
           frame loop alive without a visible top-level window. */
        PostQuitMessage(0);
        return 0;
    }
    if (message == WM_WINDOWPOSCHANGED &&
        startup_host.window_startup.window.window == window) {
        (void)pharaoh_windows_startup_host_refresh_video_bounds(&startup_host);
    }
    if (message == WM_ERASEBKGND &&
        startup_host.graphics.primary_surface != NULL) {
        return 1;
    }
    if (message == WM_PAINT) {
        PAINTSTRUCT paint;
        (void)BeginPaint(window, &paint);
        if (startup_host.startup_video_started == 0) {
            pharaoh_windows_startup_host_present_loading(&startup_host);
        } else if (dispatcher_bound != 0 &&
            (startup_host.current_window_id == WindowFrontMenu ||
             startup_host.current_window_id == WindowLogoScreen)) {
            pharaoh_windows_startup_host_present_frame(&startup_host);
        }
        (void)EndPaint(window, &paint);
        return 0;
    }
    if (message == WM_DESTROY) {
        startup_host.shutdown_requested = 1;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

/* The captured Pharaoh entry is an ANSI WinMain with four x86 stack args. */
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line,
    int show_command)
{
    PharaohWindowsFrameGate frame_gate = { 0 };
    PharaohFrameGateState gate_state = { 0 };
    PharaohFrameGateHooks gate_hooks = { 0 };
    PharaohApplicationMessageLoopContext loop = { 0 };
    HWND window;
    uint8_t post_close_requested = 0;
    (void)previous;
    (void)command_line;
    (void)show_command;
    if (pharaoh_windows_startup_host_load(&startup_host) !=
            PHARAOH_APP_CONFIGURATION_READY) {
        return 0;
    }

    if (pharaoh_windows_startup_host_open_window(&startup_host, instance,
            (PharaohApplicationWindowProcedure)bootstrap_window_proc) == 0) {
        return 0;
    }
    if (pharaoh_windows_startup_host_load_assets(&startup_host) == 0) {
        return 0;
    }
    if (pharaoh_windows_startup_host_load_pre_intro_data(&startup_host) == 0) {
        return 0;
    }
    startup_host.current_window_id = WindowLogoVideo;
    (void)pharaoh_windows_sound_open(&startup_host.sound);
    pharaoh_windows_startup_host_finish_loading(&startup_host);
    {
        char diagnostic_window[16];
        const DWORD diagnostic_length = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_WINDOW", diagnostic_window,
            sizeof(diagnostic_window));
        if (startup_host.shutdown_requested == 0 &&
            diagnostic_length == 0) {
            (void)pharaoh_windows_startup_host_play_intro(&startup_host);
        }
    }

    if (startup_host.shutdown_requested != 0 ||
        pharaoh_windows_startup_dispatch_bind(&startup_dispatch,
            &startup_host) == 0) {
        pharaoh_windows_sound_close(&startup_host.sound);
        return 0;
    }
    startup_host.startup_video_started = 1;
    dispatcher_bound = 1;
    {
        char diagnostic_window[16];
        const DWORD window_length = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_WINDOW", diagnostic_window,
            sizeof(diagnostic_window));
        const DWORD capture_length = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_CAPTURE", diagnostic_capture_path,
            sizeof(diagnostic_capture_path));
        if (window_length > 0 && window_length < sizeof(diagnostic_window)) {
            const unsigned long window_id = strtoul(diagnostic_window,
                NULL, 0);
            if(window_id==WindowCampaignMenu){
                if(pharaoh_windows_startup_dispatch_diagnostic_begin_period(&startup_dispatch))
                    diagnostic_period_path=1;
            }
            if(window_id==WindowCity){
                startup_dispatch.refresh.current_window_id=WindowMissionBriefing;
                startup_host.current_window_id=WindowMissionBriefing;
                startup_dispatch.mission_runtime=pharaoh_windows_mission_runtime_create(&startup_host,
                    &startup_dispatch.briefing,&startup_dispatch.refresh.current_window_id);
                if(startup_dispatch.mission_runtime!=NULL&&
                    pharaoh_windows_mission_runtime_diagnostic_begin_game(startup_dispatch.mission_runtime)){
                    char navigation[16];
                    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_NAVIGATION",navigation,sizeof(navigation));
                    diagnostic_game_navigation=n>0&&strcmp(navigation,"west")==0?2:n>0&&strcmp(navigation,"minimap")==0?3:1;
                    startup_host.current_window_id=WindowCity;
                    if(capture_length>0&&capture_length<sizeof(diagnostic_capture_path))diagnostic_capture_countdown=diagnostic_capture_delay();
                }
            }
            if (window_id == WindowPlayerSelection || window_id == WindowMainMenu ||
                window_id == WindowNameInput) {
                if (window_id == WindowPlayerSelection) {
                    (void)pharaoh_player_selection_load_profiles(
                        &startup_dispatch.player_selection,
                        startup_dispatch.player_selection.selected_profile);
                } else if (window_id == WindowMainMenu) {
                    startup_dispatch.main_menu_window.menu_active = 1;
                    startup_dispatch.main_menu_window.campaign_period_open = 1;
                    startup_dispatch.main_menu_window.save_directory_has_files = 1;
                    startup_dispatch.main_menu_window.selected_save_available = 1;
                }
                startup_dispatch.refresh.current_window_id =
                    (uint8_t)window_id;
                startup_host.current_window_id = (uint8_t)window_id;
                startup_host.graphics.redraw_requested = 1;
                if (window_id == WindowNameInput) {
                    (void)GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_NAME",
                        startup_dispatch.player_selection.player_name,
                        PHARAOH_PLAYER_NAME_CAPACITY);
                }
                if (capture_length > 0 &&
                    capture_length < sizeof(diagnostic_capture_path)) {
                    diagnostic_capture_countdown = 3;
                }
            }
        }
    }
    window = (HWND)startup_host.window_startup.window.window;
    frame_gate.restore.front_surface = startup_host.graphics.primary_surface;
    frame_gate.restore.back_surface = startup_host.graphics.back_buffer_surface;
    frame_gate.restore.status_state = &startup_host.log_format_state;
    frame_gate.restore.status_operations = &startup_host.log_format_operations;
    frame_gate.window = window;
    frame_gate.paused_state = &paused;
    frame_gate.report_user_data = &startup_host;
    frame_gate.report_paused = report_paused;
    frame_gate.quit_requested_state = &startup_host.shutdown_requested;
    frame_gate.dispatch_user_data = &startup_dispatch;
    frame_gate.dispatch_frame = dispatch_boot_frame;
    pharaoh_windows_frame_gate_bind(&frame_gate, &gate_state, &gate_hooks);
    loop.window = &window;
    loop.native_idle_frame_condition_first = &idle_blocked;
    loop.native_idle_frame_condition_second = &message_loop_active;
    loop.post_close_message_requested = &post_close_requested;
    loop.frame_gate_state = &gate_state;
    loop.frame_gate_hooks = &gate_hooks;
    const int32_t exit_code = pharaoh_application_message_loop_run(&loop);
    dispatcher_bound = 0;
    pharaoh_windows_startup_dispatch_close(&startup_dispatch);
    pharaoh_windows_sound_close(&startup_host.sound);
    free(startup_host.game_frame_staging_pixels);
    return (int)exit_code;
}
