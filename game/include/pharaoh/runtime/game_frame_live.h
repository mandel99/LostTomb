#ifndef PHARAOH_GAME_FRAME_LIVE_H
#define PHARAOH_GAME_FRAME_LIVE_H
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/ui/transport_cursor.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/runtime/animation_frame_state.h"
#include "pharaoh/runtime/game_tick_gate.h"
#include "pharaoh/runtime/simulation_tick.h"
#include "pharaoh/runtime/autosave_dispatch.h"
#include "pharaoh/runtime/digital_sound_stream.h"
#include "pharaoh/runtime/crt_quicktime_glue.h"
#include "pharaoh/runtime/sound_stream_fade.h"
#include "pharaoh/runtime/cursor_selection.h"
/* Native record slices; only observed fields named. */
typedef struct PharaohFrameFormationLive {
    uint8_t reserved_00[0xc];
    int16_t native_0c;
    uint8_t reserved_0e[0x32-0xe];
    int16_t native_32;
    uint8_t reserved_34[0x90-0x34];
} PharaohFrameFormationLive;
typedef struct PharaohFramePlayerLive {
    uint8_t reserved_00[0x4634];
    int32_t enemies;
    uint8_t reserved_4638[0x49a0-0x4638];
    int32_t boats_out;
    uint8_t reserved_49a4[0x49d8-0x49a4];
} PharaohFramePlayerLive;
_Static_assert(sizeof(PharaohFrameFormationLive)==0x90,"formation stride");
_Static_assert(offsetof(PharaohFrameFormationLive,native_32)==0x32,"formation field");
_Static_assert(sizeof(PharaohFramePlayerLive)==0x49d8,"player stride");
_Static_assert(offsetof(PharaohFramePlayerLive,boats_out)==0x49a0,"player field");
typedef struct PharaohFrameMessageLive {
    uint32_t hwnd,message,wparam,lparam,time;
    int32_t x,y;
} PharaohFrameMessageLive;
_Static_assert(sizeof(PharaohFrameMessageLive)==28,"Win32 MSG");
/* Each callback is one existing callee (or not-yet-ported dependency).
   For normalized owners with non-contiguous globals, the host bridge must
   synchronize their actual clean context with the live globals before/after
   the call. They must not be implemented as no-ops in production. */
typedef struct PharaohGameFrameOperationsLive {
    void *user_data;
    uint32_t (*time_get_time)(void *); /* timeGetTime, IAT 0x0056F22C */
    int32_t (*peek_message)(void *,PharaohFrameMessageLive *,uint32_t hwnd,
                            uint32_t first,uint32_t last,uint32_t remove); /* PeekMessageA, IAT 0x0056F184 */
    void (*mouse_update)(void *); /* 004CF210 */
    void (*background)(void *,int32_t); /* 004D71C0 */
    void (*invalidate_view)(void *); /* 004D6070 */
    void (*render_dispatch)(void *); /* 004D75D0 */
    void (*input_dispatch)(void *); /* 004D8310 */
    void (*reset_input)(void *); /* 004CF1F0 */
    void (*update_004c8750)(void *); /* 004C8750 */
    void (*update_004c9750)(void *); /* 004C9750 */
    void (*topbar)(void *,int32_t); /* 0051F0A0 */
    void (*sidebar)(void *,int32_t); /* 0051F680 */
    void (*update_004e2720)(void *); /* 004E2720 */
    void (*pending_prepare)(void *); /* 004CABD0 */
    void (*city_mouse_select)(void *); /* 00405F80 */
    void (*pending_commit)(void *); /* 004CA930 */
    void (*update_00536620)(void *); /* 00536620 */
    void (*close_capture)(void *); /* 00416BC0 */
    void (*refresh)(void *,int32_t); /* 004D0280 */
    void (*city_sound)(void *); /* 0041D560 */
    void (*music_update)(void *); /* 00539820 */
    void (*random_ambient)(void *); /* 0053ACF0 */
    void (*ambient_update)(void *); /* 0053B960 */
} PharaohGameFrameOperationsLive;
typedef struct PharaohGameFrameLive {
    uint32_t *frame_counter; /* 0x00E390EC */
    uint32_t *current_tick; /* 0x00E92E0C */
    uint32_t *simulation_counter; /* 0x00E94DBC */
    uint8_t *simulation_running; /* 0x00E3908C */
    const int32_t *pending; /* 0x00D3A6E4 */
    const int32_t *pending_window; /* 0x00D3A6C0 */
    const int32_t *capture_active; /* 0x006FDC40 */
    const uint32_t *capture_argument; /* 0x006FDC38 */
    const uint8_t *window_id; /* 0x00E38DDA */
    const int32_t *editor_tool; /* 0x006059E8 */
    const uint32_t *selected_tile; /* 0x00BCA2C4 */
    const int32_t *selected_formation; /* 0x00BCB9C0 */
    const PharaohFrameFormationLive *formations; /* 00BCB9C0 + index * 0x90 (native field bases BCB9CC/BCB9F2) */
    const int32_t *selected_transport; /* 0x00D05700 */
    const int32_t *selected_ship; /* 0x00D05704 */
    const uint32_t *transport_enabled; /* 0x00D05708 */
    const uint32_t *ship_enabled; /* 0x00D0570C */
    const PharaohTransportCursorWalkerRecord *walkers; /* 0x00BCD5F8 */
    const PharaohTransportCursorGrid *transport_grid;
    const uint32_t *transport_column,*transport_row,*transport_origin; /* 0x00BCA2C8/BCA2CC/BCA2D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const PharaohFramePlayerLive *players; /* 0x00EA1870 */
    int32_t *battle_active; /* 0x00E92BF0 */
    int32_t *music_fade_requested; /* 0x00F55B8C */
    const int32_t *speech_fade_requested; /* 0x00F55B90 */
    const int32_t *music_blocked; /* 0x00F55B94 */
    const int32_t *battle_enabled; /* 0x00F55B88 */
    const uint8_t *sound_enabled; /* 0x00E38E64 */
    const int32_t *locusts,*event_78d7a0,*event_78d7a8; /* 0x0078D79C, 0x0078D7A0, 0x0078D7A8 */
    const int32_t *ambient_fade; /* 0x00E38DCC */
    const char *battle_music_path; /* 0x005E1DE0 */
    PharaohAnimationFrameState *animation;
    PharaohGameTickGateState *tick_gate;
    const PharaohGameTickGateOperations *tick_operations;
    const PharaohSimulationTickContext *simulation;
    const PharaohAutosaveDispatchState *autosave;
    const PharaohAutosaveDispatchOperations *autosave_operations;
    PharaohQuickTimeGlue *quicktime;
    PharaohApplicationWindowState *window;
    const PharaohCursorSelectionOperations *cursor_operations;
    PharaohDigitalSoundDeviceState *sound;
    const PharaohDigitalSoundStreamCloseOperations *sound_operations;
    const PharaohSoundStreamFadeContext *fade;
    PharaohCrtRandom *random; /* 0x00604950 */
    const PharaohGameFrameOperationsLive *operations;
} PharaohGameFrameLive;
void pharaoh_game_frame_live(const PharaohGameFrameLive *c); /* 0x004D6B60 */
/* Its cursor selection per window (sword and bow over a legion, boats,
   clear land). Reads window_id, editor_tool, window and cursor_operations,
   plus the selection, formation and walker cells in the command windows
   0x1E, 0x1F and 0x20. */
void GameFrameUpdateCursor(const PharaohGameFrameLive *c);
#endif
