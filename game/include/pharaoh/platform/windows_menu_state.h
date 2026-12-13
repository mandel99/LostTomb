#ifndef PHARAOH_PLATFORM_WINDOWS_MENU_STATE_H
#define PHARAOH_PLATFORM_WINDOWS_MENU_STATE_H

#include <stdint.h>

#include "pharaoh/ui/menu_dropdown_input.h"
#include "pharaoh/ui/menu_system_actions.h"
#include "pharaoh/ui/settings_actions.h"
#include "pharaoh/ui/city_message_queue.h"
#include "pharaoh/scenario/mission_records.h"

struct PharaohWindowsStartupHost;
struct PharaohScenarioMetadata;

/* The live cells File row 0 (restart, 0x004023A0) reads and clears, bound
   by their owners: the loaded scene and its runtime (countdowns, tool,
   overlays, replay byte, mission records) and the city UI (0x00BC9694 and
   the editor flag 0x00605A3C). A NULL cell is not written. */
typedef struct PharaohWindowsMenuRestartCells {
    int32_t *sweep_countdown;       /* 0x0078D7B0 */
    int32_t *frog_plague_countdown; /* 0x0078D7A8 */
    int32_t *pyramid_countdown;     /* 0x0078D7A4 */
    int32_t *hail_countdown;        /* 0x0078D7A0 */
    int32_t *construction_tool;     /* 0x006059E8 */
    int32_t *building_tool_pending; /* 0x00BC9694 */
    int32_t *city_overlay;          /* 0x00E94E0C */
    int32_t *previous_city_overlay; /* 0x00E94E10 */
    const uint8_t *entry_mode;      /* 0x007027B4 */
    const int32_t *editor_mode;     /* 0x00605A3C */
    PharaohMissionRecordsState *mission_records; /* 0x004D3C40 target */
    /* 0x00516BB0 and 0x00516990, the front-end owners of entry mode 1. */
    void (*open_player_selection)(void *user_data);
    void (*open_selected_player_menu)(void *user_data);
    void *front_end_user;
} PharaohWindowsMenuRestartCells;

/* Text-entry words that the native menu rows own at runtime. The caller
   passes addresses inside its mutable row tables; a NULL entry is not bound. */
typedef struct PharaohWindowsMenuLabels {
    uint16_t *tooltips_primary;   /* native 0x005C9022: Help item 1 text entry */
    uint16_t *warnings;           /* native 0x005C9032: Help item 2 text entry */
    uint16_t *autosave;           /* native 0x005C8FF2: Options item 6 text entry */
    uint16_t *pyramid_speedup;    /* native 0x005C9002: Options item 7 text entry */
    uint16_t *classical_names;    /* native 0x005C8FD2: Options item 4 text entry */
} PharaohWindowsMenuLabels;

/* Host-owned state for the File/Options/Help/Overseers dropdown actions.
   The actions read and write these fields; the adapters in
   windows_menu_state.c copy the live host values in before each invoke and
   back out after it. Option flags and latches live in settings, which
   persists across frames (native 6DE510 and E38EF0 are not yet bound as
   host storage; F53F18, F53F1C, F53F20 and F53F4C are the city UI's label
   counters, copied in and out like the window byte). */
typedef struct PharaohWindowsMenuState {
    struct PharaohWindowsStartupHost *host;
    uint8_t *current_window;   /* host-owned live window byte, set per frame */
    uint32_t *keep_open;      /* native 0x0070571C, bound per frame */
    int32_t *label_animations; /* native 0x00F53F10, bound by the city UI */
    /* The map points 0x00784B64..0x00784DD8 the editor's Resets menu clears. */
    struct PharaohScenarioMetadata *map_points;
    PharaohSettingsActionState settings;
    /* Native 60579C..6057C3; the pinned image holds zeros here. */
    PharaohSettingsActionDefaults defaults;
    PharaohMenuSystemState menu;
    /* Native 5C9062 is not resolved; the secondary tooltip label stays here. */
    uint16_t tooltips_secondary_storage;
    /* Overseers 0x0040A0E0: the advisor window owner, bound by the runtime. */
    void (*open_advisor)(void *user_data);
    void *open_advisor_user;
    /* File rows 3..5 (0x00402450 load, 0x00402540 save, 0x00402630 delete):
       the dialog owner, bound by the host that owns the saved-game list. */
    void (*open_file_dialog)(void *user_data, int32_t mode);
    void *open_file_dialog_user;
    /* File row 2 (0x00418510 campaign continue/replay): the owner bound by
       the host that holds the campaign and scene state. */
    void (*mission_replay)(void *user_data);
    void *mission_replay_user;
    const PharaohCityMessageQueueContext *messages;
    PharaohWindowsMenuRestartCells restart_cells;
} PharaohWindowsMenuState;

/* Binds the stable owners: the settings file, the saved defaults, the sound
   device and stream operations, the message post and the row labels. */
void pharaoh_windows_menu_state_initialize(PharaohWindowsMenuState *state,
    struct PharaohWindowsStartupHost *host,
    const PharaohWindowsMenuLabels *labels);

/* Binds the per-frame owners: the live window byte and the keep-open word. */
void pharaoh_windows_menu_state_bind_frame(PharaohWindowsMenuState *state,
    uint8_t *current_window, uint32_t *keep_open);
void pharaoh_windows_menu_state_bind_map_points(PharaohWindowsMenuState *state,
    struct PharaohScenarioMetadata *metadata);
void pharaoh_windows_menu_state_bind_messages(PharaohWindowsMenuState *state,
    const PharaohCityMessageQueueContext *messages);

/* Writes the NULL-safe invoke and the state pointer for each game row of
   header 0 (File), 1 (Options), 2 (Help) or 3 (Overseers). Rows without a
   bound owner get a NULL invoke. The count must match the native row count. */
int32_t pharaoh_windows_menu_state_fill_row_actions(
    PharaohWindowsMenuState *state, int32_t header,
    PharaohMenuDropdownAction *actions, int32_t count);
/* The same for the editor's rows 0x005C9230: header 0 (File 0x00409540,
   0x00409580, 0x00409830, 0x00402BB0), 1 (the first four Options rows),
   2 (Help 0x004033F0, 0x00403410, 0x004034D0) or 3 (Resets). */
int32_t pharaoh_windows_menu_state_fill_editor_row_actions(
    PharaohWindowsMenuState *state, int32_t header,
    PharaohMenuDropdownAction *actions, int32_t count);

/* Runs the owner of one option-window control on the same synced state the
   dropdown rows use. token is the native left callback of the control's row
   or arrow (0x00402CC0, 0x004EA760, 0x00403060, 0x00402F70, 0x004032F0,
   0x00403130, 0x004031A0, 0x00403210, 0x00403270, 0x00403320, 0x00403390);
   parameter is the record's own button parameter, which native 0x00425C40
   and 0x004261D0 publish in 0x00D3B198 before the call. editor_mode is the
   live 0x00605A3C word, read only by 0x00403320. Returns 0 for a token
   without a bound owner, which is logged once. */
int32_t pharaoh_windows_menu_state_invoke_option(PharaohWindowsMenuState *state,
    uint32_t token, uint32_t parameter, uint32_t editor_mode);

#endif
