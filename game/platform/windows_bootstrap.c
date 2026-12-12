#define WIN32_LEAN_AND_MEAN
#include "pharaoh/platform/windows_mission_runtime.h"
#include "pharaoh/ui/window_ids.h"
#include <stdio.h>
#include <windows.h>
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_startup_dispatch.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_frame_gate.h"
#include "pharaoh/runtime/application_message_loop.h"
#include "pharaoh/runtime/status_log_format.h"
#include "pharaoh/runtime/cursor_selection.h"
#include "pharaoh/runtime/game_frame_live.h"
#include "pharaoh/platform/windows_cheats.h"
#include "pharaoh/platform/windows_city_keys.h"
#include "pharaoh/platform/windows_display_mode.h"
#include "pharaoh/platform/windows_city_construction.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/walker/record_queries.h"

#include <stdlib.h>
#include <string.h>
#include "pharaoh/walker/walker_state_ids.h"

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
static int32_t diagnostic_cheat_typed;
static int32_t diagnostic_cheat_prompt;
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

/* The cursor selection of the native frame 0x004D6B60, run after every
   frame: clear land with the clear-land tool (9) in the city, the bow
   for a fort's legion. The host loads no legion, transport or warship
   selection yet (0x00BCB9C0, 0x00D05700/04/08/0C), so those command windows
   keep the default cursor. */
/* Diagnostic: LOSTTOMB_DIAGNOSTIC_CURSOR_TOOL sets the construction tool once
   the city shows, and each cursor change is logged with its cursor index.
   "A,FRAME,B[,FRAME,C...]" switches tools on those frames of the scripted
   diagnostic mouse (up to four switches, one placement each). */
static int32_t diagnostic_cursor_tool = -2;
static int32_t diagnostic_next_tools[4], diagnostic_next_frames[4], diagnostic_switches,
    diagnostic_switched;
static void *diagnostic_cursor;
static void diagnose_frame_cursor(const PharaohWindowsStartupDispatch *dispatch)
{
    PharaohApplicationWindowState *const state =
        &startup_host.window_startup.window;
    if (diagnostic_cursor_tool == -2) {
        char text[64];
        const DWORD n = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_CURSOR_TOOL", text, sizeof(text));
        char *next = text;
        diagnostic_cursor_tool = n > 0 && n < sizeof(text) ?
            (int32_t)strtol(text, &next, 10) : -1;
        while (diagnostic_cursor_tool >= 0 && *next == ',' && diagnostic_switches < 4) {
            diagnostic_next_frames[diagnostic_switches] = (int32_t)strtol(next + 1, &next, 10);
            if (*next != ',') break;
            diagnostic_next_tools[diagnostic_switches++] = (int32_t)strtol(next + 1, &next, 10);
        }
    }
    if (diagnostic_cursor_tool < 0) return;
    if (dispatch->refresh.current_window_id == WindowCity) {
        int32_t *const tool =
            pharaoh_windows_mission_runtime_tool_cell(dispatch->mission_runtime);
        if (tool != NULL && diagnostic_cursor_tool < 0x10000) {
            *tool = diagnostic_cursor_tool;
            diagnostic_cursor_tool |= 0x10000;
        }
        if (tool != NULL && diagnostic_switched < diagnostic_switches &&
                pharaoh_windows_game_input_diagnostic_mouse_frame() >=
                (uint32_t)diagnostic_next_frames[diagnostic_switched])
            *tool = diagnostic_next_tools[diagnostic_switched++];
    }
    if (state->current_cursor != diagnostic_cursor) {
        int32_t index;
        diagnostic_cursor = state->current_cursor;
        for (index = 0; index < PHARAOH_APPLICATION_WINDOW_CURSOR_COUNT &&
             state->cursors[index] != diagnostic_cursor; ++index) {}
        /* The log prints value - 1: 0xWWII is window WW, cursor II. */
        pharaoh_status_log_format("OK: Cursor ", "window/index",
            (index | (int32_t)dispatch->refresh.current_window_id << 8) + 1,
            &startup_host.log_format_state, &startup_host.log_format_operations);
    }
}

static void select_frame_cursor(const PharaohWindowsStartupDispatch *dispatch)
{
    static const int32_t no_tool = 0;
    const PharaohCursorSelectionOperations cursor_operations = {
        NULL, set_game_cursor };
    const uint8_t window = dispatch->refresh.current_window_id;
    const int32_t *const tool =
        pharaoh_windows_mission_runtime_tool_cell(dispatch->mission_runtime);
    PharaohGameFrameLive frame;

    memset(&frame, 0, sizeof(frame));
    /* The command windows read the unit cells; without them the default. */
    if ((window == WindowLegionCommand || window == WindowTransportCommand ||
            window == WindowWarshipCommand) &&
            !pharaoh_windows_city_keys_frame_cursor(&frame,
                pharaoh_windows_mission_runtime_mouse_tile(dispatch->mission_runtime, 0),
                pharaoh_windows_mission_runtime_mouse_tile(dispatch->mission_runtime, 1))) {
        pharaoh_cursor_select(&startup_host.window_startup.window,
            &cursor_operations, PHARAOH_CURSOR_SELECTOR_SLOT_00);
        return;
    }
    frame.window_id = &window;
    frame.editor_tool = tool != NULL ? tool : &no_tool;
    frame.window = &startup_host.window_startup.window;
    frame.cursor_operations = &cursor_operations;
    GameFrameUpdateCursor(&frame);
}

/* Diagnostic: LOSTTOMB_DIAGNOSTIC_CONTROL=path keeps the game running and
   reads new lines of that file every frame, one command at a time:
     mouse X Y B    scripted cursor in logical pixels, buttons bit0 left, bit1 right
     tool N         construction tool cell (city only)
     key VK         WM_KEYDOWN + WM_KEYUP of that virtual key
     char TEXT      WM_CHAR for each character of TEXT
     window N       open window N with a redraw
     wait N         N frames before the next command
     capture PATH   frame capture (BMP)
     state PATH     JSON: window, tool, frames
     walkers PATH   one line per live walker: id type action x y screen_x screen_y
     poke A [V]     log (or set) one native DWORD of the loaded scene
     dump A N PATH  write N bytes of the loaded scene's native memory at A
     quit           close the game
   After each command, path.ack holds the number of commands done. */
static char control_path[MAX_PATH];
static long control_offset;
static uint32_t control_done, control_wait;
static int32_t control_loaded;

static void control_ack(void)
{
    char path[MAX_PATH + 8];
    FILE *out;
    (void)snprintf(path, sizeof(path), "%s.ack", control_path);
    if (fopen_s(&out, path, "wb") != 0) out = NULL;
    if (out != NULL) { fprintf(out, "%u\n", (unsigned)control_done); fclose(out); }
}

static void control_command(PharaohWindowsStartupDispatch *dispatch, char *line)
{
    HWND window = (HWND)startup_host.window_startup.window.window;
    char *arg = line;
    char log_line[MAX_PATH + 48];
    while (*arg != '\0' && *arg != ' ') ++arg;
    if (*arg == ' ') *arg++ = '\0';
    if (strcmp(line, "mouse") == 0) {
        char *next = arg;
        const long x = strtol(next, &next, 0), y = strtol(next, &next, 0);
        pharaoh_windows_game_input_diagnostic_mouse_set((int32_t)x, (int32_t)y,
            (uint8_t)strtoul(next, NULL, 0));
    } else if (strcmp(line, "tool") == 0) {
        int32_t *const tool = dispatch->refresh.current_window_id == WindowCity ?
            pharaoh_windows_mission_runtime_tool_cell(dispatch->mission_runtime) : NULL;
        if (tool != NULL) *tool = (int32_t)strtol(arg, NULL, 0);
    } else if (strcmp(line, "key") == 0) {
        const WPARAM key = (WPARAM)strtoul(arg, NULL, 0);
        (void)SendMessageA(window, WM_KEYDOWN, key, 0);
        (void)SendMessageA(window, WM_KEYUP, key, 0);
    } else if (strcmp(line, "char") == 0) {
        for (; *arg != '\0'; ++arg) (void)SendMessageA(window, WM_CHAR, (WPARAM)(uint8_t)*arg, 0);
    } else if (strcmp(line, "poke") == 0) {
        /* "poke ADDRESS [VALUE]": one native DWORD of the loaded scene;
           without a value it only logs the current one. */
        const PharaohMissionScene *const scene =
            pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime);
        char *next = arg, *end;
        const uint32_t address = (uint32_t)strtoul(next, &next, 0);
        const int32_t value = (int32_t)strtol(next, &end, 0);
        int32_t *const cell = scene != NULL ? pharaoh_saved_scene_native_address(
            pharaoh_mission_scene_storage(scene), address, 4) : NULL;
        if (cell != NULL && end != next) *cell = value;
        (void)snprintf(log_line, sizeof(log_line), "LostTomb: poke %08x %s %d\n",
            (unsigned)address, cell != NULL ? "value" : "unmapped",
            cell != NULL ? (int)*cell : 0);
        pharaoh_windows_diagnostic_log(log_line);
    } else if (strcmp(line, "foods") == 0) {
        /* "foods": log the scene's available food list 0x00F53DD8/0x00F53DDC. */
        const PharaohMissionScene *const scene =
            pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime);
        int used = snprintf(log_line, sizeof(log_line), "LostTomb: foods");
        if (scene != NULL) {
            const int32_t count = *pharaoh_mission_scene_food_count(scene);
            const int32_t *const ids = pharaoh_mission_scene_food_ids(scene);
            used += snprintf(log_line + used, sizeof(log_line) - (size_t)used, " count %d:", (int)count);
            for (int32_t i = 0; i < count && i < 36 && used > 0 && (size_t)used < sizeof(log_line) - 8; ++i)
                used += snprintf(log_line + used, sizeof(log_line) - (size_t)used, " %d", (int)ids[i]);
        }
        if (used > 0 && (size_t)used < sizeof(log_line) - 1) { log_line[used] = 10; log_line[used + 1] = 0; }
        pharaoh_windows_diagnostic_log(log_line);
    } else if (strcmp(line, "dump") == 0) {
        /* "dump ADDRESS SIZE PATH": write SIZE bytes of the loaded scene's
           native memory at ADDRESS to PATH (diagnostics only). */
        const PharaohMissionScene *const scene =
            pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime);
        char *next = arg;
        const uint32_t address = (uint32_t)strtoul(next, &next, 0);
        const uint32_t size = (uint32_t)strtoul(next, &next, 0);
        while (*next == ' ') ++next;
        const void *const block = scene != NULL && size != 0 ? pharaoh_saved_scene_native_address(
            pharaoh_mission_scene_storage(scene), address, size) : NULL;
        FILE *out = NULL;
        if (block != NULL && fopen_s(&out, next, "wb") == 0 && out != NULL) {
            (void)fwrite(block, 1, size, out);
            (void)fclose(out);
        }
        (void)snprintf(log_line, sizeof(log_line), "LostTomb: dump %08x %u %s\n",
            (unsigned)address, (unsigned)size, block != NULL ? "written" : "unmapped");
        pharaoh_windows_diagnostic_log(log_line);
    } else if (strcmp(line, "cheat") == 0) {
        /* The prompt action 0x0041D3D0; the frame loop then types
           LOSTTOMB_DIAGNOSTIC_CHEAT_TEXT one character a frame. */
        if (dispatch->refresh.current_window_id == WindowCity) {
            /* -1: the prompt's first frame activates field 7 first. */
            diagnostic_cheat_prompt = 1;
            diagnostic_cheat_typed = -1;
            pharaoh_windows_cheats_open(&startup_host,
                &dispatch->refresh.current_window_id);
        }
    } else if (strcmp(line, "window") == 0) {
        /* "window N": open window N with a redraw (diagnostics only; the
           end pictures 0x37..0x3A have no native entry). */
        dispatch->refresh.current_window_id = (uint8_t)strtoul(arg, NULL, 0);
        startup_host.current_window_id = dispatch->refresh.current_window_id;
        startup_host.graphics.redraw_requested = 1;
    } else if (strcmp(line, "wait") == 0) {
        control_wait = (uint32_t)strtoul(arg, NULL, 0);
    } else if (strcmp(line, "capture") == 0) {
        (void)pharaoh_windows_startup_host_capture_frame(&startup_host, arg);
    } else if (strcmp(line, "state") == 0) {
        FILE *out;
        if (fopen_s(&out, arg, "wb") != 0) out = NULL;
        const int32_t *const tool =
            pharaoh_windows_mission_runtime_tool_cell(dispatch->mission_runtime);
        if (out != NULL) {
            const PharaohMissionScene *const scene = dispatch->mission_runtime != NULL ?
                pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime) : NULL;
            const PharaohCityViewState *const view = scene != NULL ?
                pharaoh_mission_scene_view(scene)->state : NULL;
            fprintf(out, "{\"window\":%u,\"tool\":%d,\"camera_x\":%d,\"camera_y\":%d,\"city_frames\":%u,\"input_frames\":%u}\n",
                (unsigned)dispatch->refresh.current_window_id, tool != NULL ? (int)*tool : -1,
                view != NULL ? (int)*view->camera_x : -1, view != NULL ? (int)*view->camera_y : -1,
                (unsigned)diagnostic_game_frames,
                (unsigned)pharaoh_windows_game_input_diagnostic_mouse_frame());
            fclose(out);
        }
    } else if (strcmp(line, "walkers") == 0) {
        FILE *out;
        const PharaohMissionScene *const scene = dispatch->mission_runtime != NULL ?
            pharaoh_windows_mission_runtime_scene(dispatch->mission_runtime) : NULL;
        if (scene != NULL && fopen_s(&out, arg, "wb") == 0 && out != NULL) {
            const PharaohWalkerQueryRecord *const walkers =
                pharaoh_mission_scene_storage(scene)->view.walkers;
            const PharaohCityViewContext *const view = pharaoh_mission_scene_view(scene);
            for (int32_t id = 1; walkers != NULL && id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
                int32_t px = 0, py = 0;
                if (walkers[id].state != WalkerStateAlive) continue;
                pharaoh_city_view_tile_to_pixel(view->state, view->projection, view->map_bounds,
                    walkers[id].x, walkers[id].y, &px, &py);
                fprintf(out, "%d %u %u %d %d %d %d\n", (int)id, (unsigned)walkers[id].type,
                    (unsigned)walkers[id].action_state, (int)walkers[id].x, (int)walkers[id].y,
                    (int)px, (int)py);
            }
            fclose(out);
        }
    } else if (strcmp(line, "quit") == 0) {
        (void)PostMessageA(window, WM_CLOSE, 0, 0);
    }
    (void)snprintf(log_line, sizeof(log_line), "LostTomb: control %u %s %s\n",
        (unsigned)control_done + 1u, line, arg);
    pharaoh_windows_diagnostic_log(log_line);
}

static void control_frame(PharaohWindowsStartupDispatch *dispatch)
{
    char buffer[1024];
    FILE *in;
    size_t length;
    if (control_loaded == 0) {
        const DWORD n = GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CONTROL",
            control_path, sizeof(control_path));
        control_loaded = n > 0 && n < sizeof(control_path) ? 1 : -1;
        if (control_loaded > 0) control_ack();
    }
    if (control_loaded < 0) return;
    if (control_wait > 0) { --control_wait; return; }
    if (fopen_s(&in, control_path, "rb") != 0) in = NULL;
    if (in == NULL) return;
    if (fseek(in, control_offset, SEEK_SET) == 0) {
        length = fread(buffer, 1, sizeof(buffer) - 1, in);
        buffer[length] = '\0';
        /* One complete line per frame, so each command sees a frame. */
        char *const end = strchr(buffer, '\n');
        if (end != NULL) {
            control_offset += (long)(end - buffer) + 1;
            *end = '\0';
            if (end > buffer && end[-1] == '\r') end[-1] = '\0';
            if (buffer[0] != '\0' && buffer[0] != '#') {
                control_command(dispatch, buffer);
                ++control_done;
                control_ack();
            }
        }
    }
    fclose(in);
}

static void dispatch_boot_frame(void *user_data)
{
    PharaohWindowsStartupDispatch *const dispatch = user_data;
    if(diagnostic_game_navigation!=0&&dispatch->refresh.current_window_id==WindowCity){
        ++diagnostic_game_frames;
        /* LOSTTOMB_DIAGNOSTIC_LOAD=path: load that saved game on the first city
           frame through the File menu's load path (diagnostics only). */
        if(diagnostic_game_frames==1){
            char path[MAX_PATH];
            const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOAD",path,sizeof(path));
            if(n>0&&n<sizeof(path)){
                char line[64];
                const int32_t result=pharaoh_windows_mission_runtime_load_file(dispatch->mission_runtime,path);
                snprintf(line,sizeof(line),"LostTomb: diagnostic load result %d\n",(int)result);
                pharaoh_windows_diagnostic_log(line);
            }
        }
        dispatch->input.mouse_x=diagnostic_game_navigation==2?0:
            diagnostic_game_navigation==3?startup_host.graphics.render_width-100:startup_host.graphics.render_width/2;
        dispatch->input.mouse_y=diagnostic_game_navigation==3?100:startup_host.graphics.render_height/2;
        if(diagnostic_game_navigation==3) dispatch->left_press_active=(uint8_t)(diagnostic_game_frames==10);
        /* "cheat": the prompt action 0x0041D3D0, then the text of
           LOSTTOMB_DIAGNOSTIC_CHEAT_TEXT through the field-7 key path. */
        if(diagnostic_game_navigation==4&&diagnostic_game_frames==5)
            pharaoh_windows_cheats_open(&startup_host,&dispatch->refresh.current_window_id);
        /* LOSTTOMB_DIAGNOSTIC_DEBUG_PANELS="1234": F1..F4 through the key path. */
        if(diagnostic_game_frames==6) {
            char keys[8];
            const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_DEBUG_PANELS",keys,sizeof(keys));
            for(DWORD i=0;n<sizeof(keys)&&i<n;++i)
                if(keys[i]>='1'&&keys[i]<='4')
                    (void)pharaoh_windows_cheats_window_message(&startup_host,
                        &dispatch->refresh.current_window_id,WM_KEYDOWN,(uintptr_t)(VK_F1+keys[i]-'1'));
        }
        /* LOSTTOMB_DIAGNOSTIC_DEBUG_KEYS: letters as virtual keys, '^' toggles
           Ctrl and '2' is the numeric-pad 2, through the key path at frame 40. */
        if(diagnostic_game_frames==40) {
            char keys[32];
            int32_t ctrl=0;
            const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_DEBUG_KEYS",keys,sizeof(keys));
            for(DWORD i=0;n<sizeof(keys)&&i<n;++i) {
                uint32_t message=WM_KEYDOWN;
                uintptr_t key=(uintptr_t)(uint8_t)keys[i];
                if(keys[i]=='^') {ctrl=!ctrl;message=ctrl?WM_KEYDOWN:WM_KEYUP;key=VK_CONTROL;}
                else if(keys[i]=='2') key=VK_NUMPAD2;
                (void)pharaoh_windows_cheats_window_message(&startup_host,
                    &dispatch->refresh.current_window_id,message,key);
            }
        }
    } else if((diagnostic_game_navigation==4||diagnostic_cheat_prompt!=0)&&dispatch->refresh.current_window_id==WindowCheatInput) {
        /* One character a frame: field 7 recounts its length only when the
           prompt input 0x0041D310 activates it. */
        char text[64];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CHEAT_TEXT",text,sizeof(text));
        if(diagnostic_cheat_typed<0) ++diagnostic_cheat_typed;
        else if(n<sizeof(text)&&(DWORD)diagnostic_cheat_typed<n)
            (void)pharaoh_windows_cheats_window_message(&startup_host,
                &dispatch->refresh.current_window_id,WM_CHAR,(uint8_t)text[diagnostic_cheat_typed++]);
        else if(n<sizeof(text)&&(DWORD)diagnostic_cheat_typed==n&&
                GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CHEAT_SUBMIT",NULL,0)>0) {
            ++diagnostic_cheat_typed;
            (void)pharaoh_windows_cheats_window_message(&startup_host,
                &dispatch->refresh.current_window_id,WM_KEYDOWN,VK_RETURN);
        }
    }
    pharaoh_windows_startup_dispatch_frame(dispatch);
    select_frame_cursor(dispatch);
    diagnose_frame_cursor(dispatch);
    control_frame(dispatch);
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
    {
        /* Diagnostic-only: a scripted run without a capture closes once its
           mouse script has ended (a capture run closes after the capture). */
        static int32_t script_closed;
        if(script_closed==0&&diagnostic_capture_path[0]==0&&
            pharaoh_windows_game_input_diagnostic_mouse_finished()!=0) {
            script_closed=1;
            (void)PostMessageA((HWND)startup_host.window_startup.window.window,WM_CLOSE,0,0);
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
                        pharaoh_mission_scene_status(scene),*view->camera_x,*view->camera_y,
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
    /* The native class has no cursor and keeps the handle the frame last
       selected; the host restores it over the client area (the default
       before the first frame). */
    if (message == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT) {
        PharaohApplicationWindowState *const state =
            &startup_host.window_startup.window;
        if (state->current_cursor != NULL) {
            (void)SetCursor((HCURSOR)state->current_cursor);
        } else {
            const PharaohCursorSelectionOperations cursor_operations = {
                NULL, set_game_cursor };
            pharaoh_cursor_select(state, &cursor_operations,
                PHARAOH_CURSOR_SELECTOR_SLOT_00);
        }
        return TRUE;
    }
    if (dispatcher_bound != 0) {
        pharaoh_windows_startup_dispatch_mouse(&startup_dispatch,
            message, lparam);
        /* 0x00414DC9 runs the hotkey 0x0041D110 before the message switch. */
        if (pharaoh_windows_cheats_window_message(&startup_host,
                &startup_dispatch.refresh.current_window_id, message,
                (uintptr_t)wparam) != 0) {
            return 0;
        }
        if (message == WM_CHAR) {
            intptr_t ignored;
            pharaoh_windows_startup_dispatch_character(&startup_dispatch,
                wparam);
            /* 0x004150C2: the city keys follow the text field. */
            (void)pharaoh_windows_city_keys_message(&startup_host, window,
                message, (uintptr_t)wparam, (intptr_t)lparam, &ignored);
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
        /* The keyboard messages of 0x00414CD0 while a mission is bound
           (pharaoh_window_procedure_keyboard). */
        {
            intptr_t result;
            if (pharaoh_windows_city_keys_message(&startup_host, window,
                    message, (uintptr_t)wparam, (intptr_t)lparam, &result) != 0) {
                return (LRESULT)result;
            }
        }
        /* F5 and F7..F9 of 0x004158BA without a mission key table: the
           same arms over the display owner's cells. */
        if (message == WM_KEYDOWN) {
            intptr_t result;
            if (pharaoh_windows_display_mode_key(&startup_host, window,
                    (uint32_t)wparam, (intptr_t)lparam, &result) != 0) {
                return (LRESULT)result;
            }
        }
        /* Without a mission: 0x00414CD0 WM_KEYDOWN, keys 0x25..0x28
           (0x00415A65, 0x00415A8D, 0x00415AB5, 0x00415BBD): every arrow
           press, auto-repeat included, sets its scroll flag for 0x004CF660. */
        if (message == WM_KEYDOWN) {
            if (wparam == VK_LEFT) startup_host.key_scroll_west = 1;
            if (wparam == VK_RIGHT) startup_host.key_scroll_east = 1;
            if (wparam == VK_UP) startup_host.key_scroll_north = 1;
            if (wparam == VK_DOWN) startup_host.key_scroll_south = 1;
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
    pharaoh_windows_cheats_set_debug(
        pharaoh_windows_cheats_debug_requested(command_line));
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
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOG", NULL, 0) > 0)
        pharaoh_windows_city_construction_install_crash_log();
    {
        /* Diagnostic: LOSTTOMB_DIAGNOSTIC_DISPLAY_START=1..3 replaces the
           confirmed display mode 0x00E38EE4 (the settings' start mode), so a
           run can reach the confirmation window of a larger mode. */
        char text[8];
        const DWORD n = GetEnvironmentVariableA(
            "LOSTTOMB_DIAGNOSTIC_DISPLAY_START", text, sizeof(text));
        if (n > 0 && n < sizeof(text))
            startup_host.settings.display_mode_start = atoi(text);
    }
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
            if(window_id==WindowMapSelection){
                char map_mode[16];
                const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_MAP_MODE",map_mode,sizeof(map_mode));
                pharaoh_windows_startup_dispatch_diagnostic_open_map_selection(&startup_dispatch,
                    n>0&&n<sizeof(map_mode)&&strcmp(map_mode,"campaign")==0);
                if(capture_length>0&&capture_length<sizeof(diagnostic_capture_path))diagnostic_capture_countdown=3;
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
                    diagnostic_game_navigation=n>0&&strcmp(navigation,"west")==0?2:n>0&&strcmp(navigation,"minimap")==0?3:
                        n>0&&strcmp(navigation,"cheat")==0?4:1;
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
                    /* A capture delay lets a scripted mouse open a
                       further window (campaign, high scores...). */
                    diagnostic_capture_countdown = GetEnvironmentVariableA(
                        "LOSTTOMB_DIAGNOSTIC_CAPTURE_DELAY", NULL, 0) > 0 ?
                        diagnostic_capture_delay() : 3;
                }
            }
        }
    }
    window = (HWND)startup_host.window_startup.window.window;
    frame_gate.restore.front_surface = startup_host.graphics.primary_surface;
    frame_gate.restore.back_surface = startup_host.graphics.back_buffer_surface;
    frame_gate.front_surface_cell = &startup_host.graphics.primary_surface;
    frame_gate.back_surface_cell = &startup_host.graphics.back_buffer_surface;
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
