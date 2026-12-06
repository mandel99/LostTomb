#ifndef PHARAOH_UI_MENU_SYSTEM_ACTIONS_H
#define PHARAOH_UI_MENU_SYSTEM_ACTIONS_H

#include "pharaoh/ui/settings_actions.h"

/* Unknown restart slots keep their native positional identity and observed
 * DWORD width. No meaning is inferred from their database pointer types. */
typedef struct PharaohMenuRestartSlots {
    uint32_t slot_78d7b0, slot_78d7a8, slot_78d7a4, slot_78d7a0;
    uint32_t slot_6059e8, slot_bc9694, slot_e94e0c, slot_e94e10;
} PharaohMenuRestartSlots;

typedef struct PharaohMenuSystemState {
    PharaohSettingsActionState *ui;
    uint32_t menu_refresh_requested;
    uint16_t *tooltips_label_primary;
    uint16_t *tooltips_label_secondary;
    uint16_t *warnings_label;
    uint16_t *autosave_label;
    uint16_t *pyramid_label;
    uint16_t *classical_names_label;
    PharaohMenuRestartSlots restart;
    uint32_t editor_mode;
    uint8_t entry_mode;
    uint32_t sound_ready;
    uint32_t file_selection_state;
    uint8_t map_selection_active;
    uint32_t file_dialog_latch;
    void *user_data;
    void (*show_help)(void *user_data, int32_t id, int32_t arg2, int32_t arg3);
    int32_t (*show_window)(void *user_data, uintptr_t window, int32_t command);
    uintptr_t (*shell_execute)(void *user_data, uintptr_t window,
        const char *operation, const char *filename, const char *parameters,
        const char *directory, int32_t show);
    void (*reset_mission_records)(void *user_data); /* 004D3C40 */
    void (*call_516bb0)(void *user_data);
    void (*call_516990)(void *user_data);
    void (*show_main_menu_window)(void *user_data); /* 004CB6A0 */
    void (*initialize_file_selector)(void *user_data, uint8_t maps);
} PharaohMenuSystemState;

void pharaoh_menu_request_escape(PharaohMenuSystemState *state);
void pharaoh_menu_help(PharaohMenuSystemState *state);
void pharaoh_menu_about(PharaohMenuSystemState *state);
void pharaoh_menu_open_editor_guide(PharaohMenuSystemState *state);
void pharaoh_menu_restart(PharaohMenuSystemState *state);
void pharaoh_menu_custom_maps_open(PharaohMenuSystemState *state);
void pharaoh_menu_cycle_tooltips(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_warnings(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_autosave(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_pyramid_speedup(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_classical_names(PharaohMenuSystemState *state);

#endif
