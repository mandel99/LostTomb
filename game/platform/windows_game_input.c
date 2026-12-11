#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_clock.h"
#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/runtime/sound_initialization.h"
#include "pharaoh/runtime/sound_catalog_live.h"
#include "pharaoh/runtime/music_config_live.h"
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
/* The paths of 0x0053B130, read from the pinned EXE. */
static const char *const walker_sound_paths[51] = {
    "audio\\wavs\\hyena_r.wav", "audio\\wavs\\hyenaroam.wav", "audio\\wavs\\hyenaatk.wav",
    "audio\\wavs\\hyenadie.wav", "audio\\wavs\\lion_r.wav", "audio\\wavs\\liondie.wav",
    "audio\\wavs\\scorpion_r.wav", "audio\\wavs\\scorpiondie.wav", "audio\\wavs\\asp_r.wav",
    "audio\\wavs\\aspdie.wav", "audio\\wavs\\ostrich_r.wav", "audio\\wavs\\ostrichroam.wav",
    "audio\\wavs\\ostrichdie.wav", "audio\\wavs\\ostrichrun.wav", "audio\\wavs\\antelop_r.wav",
    "audio\\wavs\\anteloproam.wav", "audio\\wavs\\antelopdie.wav", "audio\\wavs\\anteloprun.wav",
    "audio\\wavs\\hippo_r.wav", "audio\\wavs\\hippoatk.wav", "audio\\wavs\\hippodie.wav",
    "audio\\wavs\\croc_r.wav", "audio\\wavs\\crocatk.wav", "audio\\wavs\\crocdie.wav",
    "audio\\wavs\\bird_r.wav", "audio\\wavs\\birdroam.wav", "audio\\wavs\\birddie.wav",
    "audio\\wavs\\sentry_atk.wav", "audio\\wavs\\police_atk.wav", "audio\\wavs\\arch_atk.wav",
    "audio\\wavs\\spear_atk.wav", "audio\\wavs\\chariot_atk.wav", "audio\\wavs\\chariot_die.wav",
    "audio\\wavs\\hunt_ant_atk.wav", "audio\\wavs\\hunt_ost_atk.wav", "audio\\wavs\\hunt_bird_atk.wav",
    "audio\\wavs\\sword_atk.wav", "audio\\wavs\\ship_arrow.wav", "audio\\wavs\\ship_die.wav",
    "audio\\wavs\\die1.wav", "audio\\wavs\\die2.wav", "audio\\wavs\\die3.wav",
    "audio\\wavs\\die4.wav", "audio\\wavs\\die5.wav", "audio\\wavs\\die6.wav",
    "audio\\wavs\\die7.wav", "audio\\wavs\\die8.wav", "audio\\wavs\\dieg1.wav",
    "audio\\wavs\\dieg2.wav", "audio\\wavs\\dieg3.wav", "audio\\wavs\\dieg4.wav",
};

/* The paths of 0x0053BCF0, read from the pinned EXE. */
static const char *const environment_sound_paths[48] = {
    "audio\\wavs\\desert_r.wav", "audio\\wavs\\desert1.wav", "audio\\wavs\\desert2.wav",
    "audio\\wavs\\desert3.wav", "audio\\wavs\\desert4.wav", "audio\\wavs\\desert5.wav",
    "audio\\wavs\\desert6.wav", "audio\\wavs\\desert7.wav", "audio\\wavs\\water_r.wav",
    "audio\\wavs\\water1.wav", "audio\\wavs\\water2.wav", "audio\\wavs\\water3.wav",
    "audio\\wavs\\water4.wav", "audio\\wavs\\water5.wav", "audio\\wavs\\water6.wav",
    "audio\\wavs\\water7.wav", "audio\\wavs\\rock_r.wav", "audio\\wavs\\rock1.wav",
    "audio\\wavs\\rock2.wav", "audio\\wavs\\rock3.wav", "audio\\wavs\\rock4.wav",
    "audio\\wavs\\rock5.wav", "audio\\wavs\\rock6.wav", "audio\\wavs\\rock7.wav",
    "audio\\wavs\\farm_r.wav", "audio\\wavs\\farm1.wav", "audio\\wavs\\farm2.wav",
    "audio\\wavs\\farm3.wav", "audio\\wavs\\farm4.wav", "audio\\wavs\\farm5.wav",
    "audio\\wavs\\farm6.wav", "audio\\wavs\\farm7.wav", "audio\\wavs\\flood_r.wav",
    "audio\\wavs\\flood1.wav", "audio\\wavs\\flood2.wav", "audio\\wavs\\flood3.wav",
    "audio\\wavs\\flood4.wav", "audio\\wavs\\flood5.wav", "audio\\wavs\\flood6.wav",
    "audio\\wavs\\flood7.wav", "audio\\wavs\\forest_r.wav", "audio\\wavs\\forest1.wav",
    "audio\\wavs\\forest2.wav", "audio\\wavs\\forest3.wav", "audio\\wavs\\forest4.wav",
    "audio\\wavs\\forest5.wav", "audio\\wavs\\forest6.wav", "audio\\wavs\\forest7.wav",
};

/* 0x0053BC80 takes no context: the catalog runs with this binding set. */
static const PharaohSoundVariantBindings *environment_binding;
static void environment_bind(int32_t id,const char *path,int32_t mode)
{
    pharaoh_sound_load_variant(environment_binding,id,path,mode);
}
/* 0x0053BCF0 and 0x0053B130 follow the object sounds 0x00539D60 natively. */
static void input_bind_catalogs(PharaohWindowsGameInput *input,
    const PharaohSoundFileIdLoadContext *load)
{
    const PharaohSoundVariantBindings variants={input->environment_sounds,load};
    PharaohPhraseCatalogLive environment={.channels=(uint32_t *)(void *)input->environment_sounds,
        .bind=environment_bind};
    PharaohWalkerCatalogLive walkers={.channels=input->walker_sounds,.load=load};
    memcpy((void *)environment.paths,environment_sound_paths,sizeof environment.paths);
    memcpy((void *)walkers.paths,walker_sound_paths,sizeof walkers.paths);
    environment_binding=&variants;
    pharaoh_phrase_sound_initialize_catalog(&environment);
    environment_binding=NULL;
    pharaoh_walker_sound_initialize_catalog(&walkers);
}
/* The music manager is the native global 0x00E39180, built by its static
   constructor 0x004CDFC0; 0x00F55B98 holds the current track's delay. */
static PharaohMusicManager input_music;
static uint32_t input_music_delay_ms;
/* strtok 0x00561DB1 and strtol 0x00562DCB read the CRT state: the token
   position and the C-locale character table 0x00604C58 (width 1, no
   locale handle 0x0126648C). */
static PharaohByteTokenizer input_music_tokenizer;
static const uint32_t input_music_locale=0;
static const int32_t input_music_width=1;
static const uint16_t *input_music_character_table;
static const uint8_t input_music_no_drive=0;

/* 0x005394F0 after the file table: disable the manager 0x00539A40, read
   music.txt 0x00539250 and force the population range 0x00539730 for the
   mission 0x00E38EA8 and the population 0x00EA1894 of start-up. */
static void input_initialize_music(PharaohWindowsStartupHost *host)
{
    const PharaohCrtLocaleCaseContext locale={&input_music_locale,
        &input_music_width,&input_music_character_table,NULL,NULL};
    const PharaohCrtIntegerParseLive parse={&locale,host->crt_error.errno_value};
    const PharaohMusicConfigLive config={
        .destination=&input_music,.global_manager=&input_music,
        .drive=&input_music_no_drive,.tokenizer=&input_music_tokenizer,
        .open=&host->crt.stream_open,.parse=&parse,
        .read_line=pharaoh_windows_crt_runtime_fgets,
        .close=pharaoh_windows_crt_runtime_fclose,
        .config_path="music.txt",.text_mode="rt",.binary_mode="rb",
        .delimiters=" ,\t\n",.ambient_marker="AMBIENT",.ambient_flag="A",
        .local_format="audio\\music\\%s",
        /* The original CD fallback 0x005F905C stays commented out:
               .media_format="%c:\\audio\\music\\%s" with the drive 0x00E38E62.
           A track missing locally (music.txt names Hapj-A.mp3, Jrj-Hb-sd.mp38
           and amber.mp3A) keeps its relative path, so no CD drive is touched;
           the zero drive cell prints nothing through the precision-0 %d. */
        .media_format="%.0daudio\\music\\%s"};
    input_music_character_table=__pctype_func();
    pharaoh_music_global_construct(&input_music);
    pharaoh_music_manager_set_enabled(&input_music,0);
    pharaoh_music_read_config_live(&config);
    /* No city is loaded yet: the population cell is still zero. */
    pharaoh_music_manager_select_population_range(&input_music,
        host->settings.mission_id,0,
        PHARAOH_SOUND_INITIALIZATION_FORCE_TRACK_SELECTION);
}

PharaohMusicManager *pharaoh_windows_game_input_music(
    const PharaohWindowsGameInput *input,uint32_t **delay_ms)
{
    if(input==NULL||!input->files_initialized)return NULL;
    *delay_ms=&input_music_delay_ms;
    return &input_music;
}

static void input_bind_sound_files(PharaohWindowsGameInput *input,
    PharaohWindowsStartupHost *host)
{
    if(!input->files_initialized){
        const PharaohSoundFileIdLoadContext load={
            &input->files,&input_file_memory,&input_file_operations,0};
        pharaoh_sound_file_table_construct(&input->files,&input->table_bytes);
        (void)pharaoh_sound_file_table_resize(&input->files,
            PHARAOH_SOUND_INITIALIZATION_FILE_CAPACITY,&input_file_memory);
        input_initialize_music(host);
        const PharaohBuildingSoundFileContext buildings={input->building_sounds,&load};
        pharaoh_building_sound_files_initialize(&buildings);
        input_bind_catalogs(input,&load);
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
static int32_t diagnostic_controlled, diagnostic_mouse_placed;

static void load_diagnostic_mouse(void)
{
    char script[1024];
    const DWORD length = GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_MOUSE",
        script, sizeof(script));
    diagnostic_loaded = 1;
    /* LOSTTOMB_DIAGNOSTIC_CONTROL: the control file drives the scripted
       mouse from its first frame (pharaoh_windows_game_input_diagnostic_mouse_set). */
    /* LOSTTOMB_DIAGNOSTIC_LIVE=1 keeps the control file for observation
       commands (dump, poke, state, walkers) but leaves the real mouse and
       keyboard to the player. */
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_LIVE", NULL, 0) > 0) return;
    if (GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CONTROL", NULL, 0) > 0) {
        diagnostic_controlled = 1;
        diagnostic_active = 1;
        return;
    }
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
    /* Until the first event the scripted cursor rests at the render centre,
       so the real cursor never reaches the game (no edge scroll from it). */
    /* A control file that has not placed the cursor yet keeps it centred
       as well: a cursor at 0,0 scrolls the city and that stops its ticks. */
    if ((diagnostic_next_event == 0 && diagnostic_controlled == 0) ||
            (diagnostic_controlled != 0 && diagnostic_mouse_placed == 0)) {
        diagnostic_current.x = mouse->cursor_scale_x / 2;
        diagnostic_current.y = mouse->cursor_scale_y / 2;
        diagnostic_current.buttons = 0;
    }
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

uint32_t pharaoh_windows_game_input_diagnostic_mouse_frame(void)
{
    return diagnostic_frame;
}

void pharaoh_windows_game_input_diagnostic_mouse_set(int32_t x, int32_t y,
    uint8_t buttons)
{
    if(diagnostic_loaded==0) load_diagnostic_mouse();
    if(diagnostic_controlled==0) return;
    diagnostic_current.x=x;diagnostic_current.y=y;diagnostic_current.buttons=buttons;
    diagnostic_mouse_placed=1;
}

int32_t pharaoh_windows_game_input_diagnostic_mouse_finished(void)
{
    return diagnostic_active!=0&&diagnostic_controlled==0&&diagnostic_event_count!=0&&diagnostic_next_event==diagnostic_event_count&&
        diagnostic_frame>=diagnostic_events[diagnostic_event_count-1].frame+60u;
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
    mouse->current_time=pharaoh_windows_time_ms(); /* E92E0C */
    /* The native fullscreen cursor cannot leave the screen, so pushing past
       an edge holds the sample on it for the 0x004CF660 edge test. A cursor
       that left this window between two WM_MOUSEMOVE messages is held on the
       nearest client edge the same way while the game window is active. */
    if(pharaoh_windows_game_input_diagnostic_mouse_active()==0&&
        GetForegroundWindow()==(HWND)host->window_startup.window.window) {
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
const int32_t *pharaoh_windows_game_input_walker_sounds(const PharaohWindowsGameInput *input)
{
    return input!=NULL&&input->files_initialized?
        (const int32_t *)(const void *)input->walker_sounds:NULL;
}
const int32_t *pharaoh_windows_game_input_ambient_sounds(const PharaohWindowsGameInput *input,
    const int32_t **building_rows)
{
    _Static_assert(sizeof(PharaohSoundVariants)==48&&sizeof(PharaohBuildingSoundBank)==20,
        "ambient sample row strides");
    if(input==NULL||!input->files_initialized) return NULL;
    *building_rows=(const int32_t *)(const void *)input->building_sounds;
    return (const int32_t *)(const void *)input->environment_sounds;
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
