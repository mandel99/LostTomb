#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/runtime/sound_initialization.h"
#include <mmsystem.h>
#include <share.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(PharaohSoundNameEntry)==sizeof(PharaohDigitalSoundFileEntry),
    "native sound filename entry stride");
_Static_assert(offsetof(PharaohSoundNameEntry,buffer)==
    offsetof(PharaohDigitalSoundFileEntry,name),"native shared filename pointer");

static void *input_allocate_names(void *data,uint32_t bytes)
{ (void)data;return calloc(1,bytes); }
static void input_construct_names(void *data,PharaohSoundNameEntry *entries,int32_t count)
{
    (void)data;
    for(int32_t i=0;i<count;++i) (void)pharaoh_sound_name_entry_construct(&entries[i]);
}
static void input_free_string(void *data,void *buffer);
/* Vector deleting destructor (flags 3): destroy the counted entries in reverse
   and free the new[] block that starts at the count DWORD. */
static PharaohSoundNameEntry *input_delete_names(void *data,PharaohSoundNameEntry *entries,
    uint32_t flags)
{
    uint32_t *const block=(uint32_t *)entries-1;
    (void)data;
    const PharaohSoundFileMemoryOperations release={.release_buffer=input_free_string};
    for(uint32_t i=block[0];i>0;--i) pharaoh_sound_name_entry_destroy(&entries[i-1],&release);
    if(flags&1u) free(block);
    return (PharaohSoundNameEntry *)block;
}
static void input_free_string(void *data,void *buffer)
{ (void)data;free(buffer); }
static char *input_copy_string(void *data,const char *text)
{ (void)data;return _strdup(text); }
static void *input_open_sound(void *data,const char *path,const char *mode,uint32_t flags)
{
    (void)data;
    if(path[0]=='\0')return NULL; /* Native empty-path fopen failure. */
    return _fsopen(path,mode,(int)flags);
}
static void input_close_sound(void *data,void *file)
{ (void)data;(void)fclose(file); }

static const PharaohSoundFileMemoryOperations input_file_memory={
    NULL,input_allocate_names,input_construct_names,input_delete_names,input_free_string,
    input_copy_string};
static const PharaohSoundFileIdFileOperations input_file_operations={
    NULL,input_open_sound,input_close_sound};

/* Reuse the actual500-entry table and19 interface registrations. Other sound
 * categories remain with their respective owners; this is not5394F0 credit. */
static void input_bind_sound_files(PharaohWindowsGameInput *input,
    PharaohWindowsStartupHost *host)
{
    if(!input->files_initialized){
        const PharaohSoundFileIdLoadContext load={
            &input->files,&input_file_memory,&input_file_operations,0};
        pharaoh_sound_file_table_construct(&input->files,&input->table_bytes);
        (void)pharaoh_sound_file_table_resize(&input->files,
            PHARAOH_SOUND_INITIALIZATION_FILE_CAPACITY,&input_file_memory);
        const PharaohBuildingSoundFileContext buildings={input->building_sounds,&load};
        pharaoh_building_sound_files_initialize(&buildings);
        pharaoh_sound_effect_files_initialize(&input->effects,&load);
        input->files_initialized=1;
    }
    host->sound.state.sound_file_count=input->files.count;
    host->sound.state.sound_files=(PharaohDigitalSoundFileEntry *)(void *)input->files.entries;
}
static PharaohSoundEffectRequestState input_sound_state(
    PharaohWindowsGameInput *input,PharaohWindowsStartupHost *host)
{
    const PharaohSoundEffectRequestState state={host->sound.ready,
        (uint8_t)(host->settings.sound_effects_enabled!=0),
        (const int32_t *)(const void *)input->effects.values,
        host->settings.sound_effects_volume,&input->request};
    return state;
}
static void input_play_sound(void *data,const PharaohSoundEffectPlayRequest *request)
{
    PharaohWindowsStartupHost *const host=data;
    const PharaohDigitalSoundRequest actual={request->sample_match_tag,
        request->sound_file_id,request->volume,request->pan,request->loop_count};
    (void)pharaoh_digital_sound_play_sample(&host->sound.state,
        &host->sound.device_operations,&actual);
}
static void input_cursor_position(void *data,PharaohMousePoint *point)
{
    POINT actual;
    const PharaohMouseUpdateState *const mouse=data;
    /* Native4CF210 ignores GetCursorPos's return. Its valid-sample contract
     * is the same as the existing complete C owner. The native runs
     * fullscreen with its client at the screen origin; a window placed
     * elsewhere reports the same client-relative point as WM_MOUSEMOVE,
     * held inside the client like the fullscreen cursor. */
    (void)GetCursorPos(&actual);
    int32_t x=actual.x-mouse->viewport_left,y=actual.y-mouse->viewport_top;
    const int32_t width=mouse->viewport_right-mouse->viewport_left;
    const int32_t height=mouse->viewport_bottom-mouse->viewport_top;
    if(width>0&&height>0) {
        x=x<0?0:x>=width?width-1:x;
        y=y<0?0:y>=height?height-1:y;
    }
    point->x=x;point->y=y;
}

void pharaoh_windows_game_input_message(PharaohWindowsGameInput *input,
    uint32_t message,intptr_t parameter)
{
    if(message!=WM_MOUSEMOVE&&message!=WM_LBUTTONDOWN&&message!=WM_LBUTTONUP&&
        message!=WM_RBUTTONDOWN&&message!=WM_RBUTTONUP)return;
    if(message==WM_LBUTTONDOWN){input->left_message=1;input->mouse.raw_button_bits|=1;}
    if(message==WM_LBUTTONUP)input->mouse.raw_button_bits&=UINT8_C(0xfe);
    if(message==WM_RBUTTONDOWN)input->mouse.raw_button_bits|=2;
    if(message==WM_RBUTTONUP)input->mouse.raw_button_bits&=UINT8_C(0xfd);
    input->mouse.cursor_sample_x=(int16_t)(uint16_t)(uint32_t)parameter;
    input->mouse.cursor_sample_y=(int16_t)(uint16_t)((uint32_t)parameter>>16);
}

void pharaoh_windows_diagnostic_log(const char *line)
{
    char path[MAX_PATH];
    OutputDebugStringA(line);
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOG", path, sizeof(path)) > 0 &&
        GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LOG", path, sizeof(path)) < sizeof(path)) {
        FILE *const file = fopen(path, "a");
        if (file != NULL) {
            (void)fputs(line, file);
            (void)fclose(file);
        }
    }
}

/* Diagnostic-only scripted mouse (LOSTTOMB_DIAGNOSTIC_MOUSE). Syntax:
   "frame,x,y,buttons;..." with game-logical x/y and buttons bit0 = left down,
   bit1 = right down. An event takes effect at the given update count and holds
   until the next event. It writes only the raw sample and raw button bits, so
   the native pharaoh_mouse_update transitions run unchanged. Each applied event
   and each update while scripted logs one line with OutputDebugString. */
typedef struct DiagnosticMouseEvent {
    uint32_t frame;
    int32_t x, y;
    uint8_t buttons;
} DiagnosticMouseEvent;

static DiagnosticMouseEvent diagnostic_events[64];
static uint32_t diagnostic_event_count, diagnostic_next_event, diagnostic_frame;
static int32_t diagnostic_active, diagnostic_loaded;
static DiagnosticMouseEvent diagnostic_current;

static void load_diagnostic_mouse(void)
{
    char script[1024];
    const DWORD length = GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_MOUSE",
        script, sizeof(script));
    diagnostic_loaded = 1;
    if (length == 0 || length >= sizeof(script)) return;
    char *cursor = script;
    while (*cursor != '\0' && diagnostic_event_count < 64) {
        char *next = NULL;
        const unsigned long frame = strtoul(cursor, &next, 0);
        if (next == cursor || *next != ',') break;
        cursor = next + 1;
        const long x = strtol(cursor, &next, 0);
        if (next == cursor || *next != ',') break;
        cursor = next + 1;
        const long y = strtol(cursor, &next, 0);
        if (next == cursor || *next != ',') break;
        cursor = next + 1;
        const unsigned long buttons = strtoul(cursor, &next, 0);
        if (next == cursor) break;
        diagnostic_events[diagnostic_event_count].frame = (uint32_t)frame;
        diagnostic_events[diagnostic_event_count].x = (int32_t)x;
        diagnostic_events[diagnostic_event_count].y = (int32_t)y;
        diagnostic_events[diagnostic_event_count].buttons = (uint8_t)buttons;
        ++diagnostic_event_count;
        cursor = next;
        if (*cursor == ';') ++cursor;
    }
    diagnostic_active = diagnostic_event_count != 0;
}

/* Applies the script for this update. The sample is the logical position
   converted back to the sample space: sample = logical*viewport/render. */
static void apply_diagnostic_mouse(PharaohMouseUpdateState *mouse)
{
    if (diagnostic_loaded == 0) load_diagnostic_mouse();
    if (diagnostic_active == 0) return;
    ++diagnostic_frame;
    while (diagnostic_next_event < diagnostic_event_count &&
        diagnostic_events[diagnostic_next_event].frame <= diagnostic_frame) {
        diagnostic_current = diagnostic_events[diagnostic_next_event++];
        {
            char line[160];
            (void)snprintf(line, sizeof(line),
                "LostTomb: diagnostic mouse event frame %u logical %d,%d buttons %u\n",
                (unsigned)diagnostic_frame, (int)diagnostic_current.x,
                (int)diagnostic_current.y, (unsigned)diagnostic_current.buttons);
            pharaoh_windows_diagnostic_log(line);
        }
    }
    if (diagnostic_next_event == 0) return;
    const int64_t render_w = mouse->cursor_scale_x;
    const int64_t render_h = mouse->cursor_scale_y;
    const int64_t view_w = (int64_t)mouse->viewport_right - mouse->viewport_left;
    const int64_t view_h = (int64_t)mouse->viewport_bottom - mouse->viewport_top;
    if (render_w <= 0 || render_h <= 0 || view_w <= 0 || view_h <= 0) return;
    /* pharaoh_mouse_update overwrites the sample with the real cursor while
       cursor_sample_enabled is set; a scripted sample must survive that. */
    mouse->cursor_sample_enabled = 0;
    mouse->cursor_sample_x = (int16_t)((int64_t)diagnostic_current.x * view_w / render_w);
    mouse->cursor_sample_y = (int16_t)((int64_t)diagnostic_current.y * view_h / render_h);
    mouse->raw_button_bits = diagnostic_current.buttons;
}

/* Diagnostic-only: tells the startup dispatch that the mouse is scripted, so
   it can move its own press latches from the native cells the script writes
   instead of the Win32 messages it never receives. */
int32_t pharaoh_windows_game_input_diagnostic_mouse_active(void)
{
    if(diagnostic_loaded==0) load_diagnostic_mouse();
    return diagnostic_active;
}

PharaohMouseUpdateStatus pharaoh_windows_game_input_update(
    PharaohWindowsGameInput *input,PharaohWindowsStartupHost *host)
{
    input_bind_sound_files(input,host);
    PharaohMouseUpdateState *const mouse=&input->mouse;
    mouse->cursor_sample_enabled=host->city_scroll_requested; /*E38DCC*/
    mouse->cursor_scale_x=host->graphics.render_width; /*E38D9C*/
    mouse->cursor_scale_y=host->graphics.render_height; /*E38D98*/
    mouse->viewport_left=host->video_screen_bounds.left;
    mouse->viewport_top=host->video_screen_bounds.top;
    mouse->viewport_right=host->video_screen_bounds.right;
    mouse->viewport_bottom=host->video_screen_bounds.bottom;
    mouse->current_time=timeGetTime();
    /* The native fullscreen cursor cannot leave the screen, so pushing past
       an edge holds the sample on it for the 0x004CF660 edge test. A cursor
       that left this window between two WM_MOUSEMOVE messages is held on the
       nearest client edge the same way while the game window is active. */
    if(GetForegroundWindow()==(HWND)host->window_startup.window.window) {
        POINT actual;
        const int32_t width=mouse->viewport_right-mouse->viewport_left;
        const int32_t height=mouse->viewport_bottom-mouse->viewport_top;
        if(width>0&&height>0&&GetCursorPos(&actual)) {
            const int32_t x=actual.x-mouse->viewport_left,y=actual.y-mouse->viewport_top;
            if(x<0||y<0||x>=width||y>=height) {
                mouse->cursor_sample_x=(int16_t)(x<0?0:x>=width?width-1:x);
                mouse->cursor_sample_y=(int16_t)(y<0?0:y>=height?height-1:y);
            }
        }
    }
    apply_diagnostic_mouse(mouse);
    PharaohSoundEffectRequestState sound=input_sound_state(input,host);
    const PharaohSoundEffectRequestOperations sound_ops={host,input_play_sound};
    const PharaohMouseUpdateOperations mouse_ops={mouse,input_cursor_position};
    return pharaoh_mouse_update(mouse,&mouse_ops,&sound,&sound_ops);
}

void pharaoh_windows_game_input_effect(PharaohWindowsGameInput *input,
    PharaohWindowsStartupHost *host,int32_t slot)
{
    input_bind_sound_files(input,host);
    PharaohSoundEffectRequestState sound=input_sound_state(input,host);
    pharaoh_windows_sound_effect(&host->sound,&sound,slot);
}
void pharaoh_windows_game_input_bind_sound(PharaohWindowsGameInput *input,
    PharaohWindowsStartupHost *host,PharaohSoundEffectRequestState *state,
    PharaohDigitalSoundDeviceContext *player)
{
    input_bind_sound_files(input,host);
    *state=input_sound_state(input,host);
    *player=(PharaohDigitalSoundDeviceContext){&host->sound.state,&host->sound.device_operations};
}
void pharaoh_windows_game_input_close(PharaohWindowsGameInput *input,
    PharaohWindowsStartupHost *host)
{
    if(input->files_initialized){
        host->sound.state.sound_files=NULL;host->sound.state.sound_file_count=0;
        pharaoh_sound_file_table_destroy(&input->files,&input->table_bytes,&input_file_memory);
        input->files_initialized=0;
    }
    host->game_input=NULL;
}
