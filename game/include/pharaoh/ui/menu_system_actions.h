#ifndef PHARAOH_UI_MENU_SYSTEM_ACTIONS_H
#define PHARAOH_UI_MENU_SYSTEM_ACTIONS_H

#include "pharaoh/ui/settings_actions.h"

/* The DWORD cells Restart clears, named after their other native readers. */
typedef struct PharaohMenuRestartSlots {
    uint32_t sweep_countdown; /* 0x0078D7B0 */
    uint32_t frog_plague_countdown; /* 0x0078D7A8 */
    uint32_t pyramid_countdown; /* 0x0078D7A4 */
    uint32_t hail_countdown; /* 0x0078D7A0 */
    uint32_t construction_tool; /* 0x006059E8 */
    uint32_t building_tool_pending; /* 0x00BC9694 */
    uint32_t city_overlay; /* 0x00E94E0C */
    uint32_t previous_city_overlay; /* 0x00E94E10 */
} PharaohMenuRestartSlots;

typedef struct PharaohMenuSystemState {
    PharaohSettingsActionState *ui;
    uint32_t menu_refresh_requested; /* 0x0070571C */
    uint16_t *tooltips_label_primary; /* 0x005C9022, city menu */
    uint16_t *tooltips_label_secondary; /* 0x005C9062, editor menu */
    uint16_t *warnings_label; /* 0x005C9032 */
    uint16_t *autosave_label; /* 0x005C8FF2 */
    uint16_t *pyramid_label; /* 0x005C9002 */
    uint16_t *classical_names_label; /* 0x005C8FD2 */
    PharaohMenuRestartSlots restart;
    uint32_t editor_mode; /* 0x00605A3C */
    uint8_t entry_mode; /* 0x007027B4 */
    uint32_t sound_ready; /* 0x00F55B88 */
    uint32_t file_selection_state; /* 0x00E20998 */
    uint8_t map_selection_active; /* 0x00D3B1C0 */
    uint32_t file_dialog_latch; /* 0x00F53F2C */
    const char *open_operation; /* 0x005761D8 "open" */
    const char *editor_guide_filename; /* 0x005761E0 */
    void *user_data;
    void (*show_help)(void *user_data, int32_t id, int32_t arg2,
        int32_t arg3); /* 0x004C5BF0 */
    /* ShowWindow, IAT 0x0056F178 */
    int32_t (*show_window)(void *user_data, uintptr_t window, int32_t command);
    /* ShellExecuteA, IAT 0x0056F16C */
    uintptr_t (*shell_execute)(void *user_data, uintptr_t window,
        const char *operation, const char *filename, const char *parameters,
        const char *directory, int32_t show);
    void (*reset_mission_records)(void *user_data); /* 0x004D3C40 */
    void (*open_player_selection)(void *user_data); /* 0x00516BB0 */
    void (*open_selected_player_menu)(void *user_data); /* 0x00516990 */
    void (*show_main_menu_window)(void *user_data); /* 0x004CB6A0 */
    void (*initialize_file_selector)(void *user_data,
        uint8_t maps); /* 0x004CDFF0 */
    int32_t *new_map_size; /* 0x00605A18 */
    const int32_t *map_region; /* 0x00BCA2B8 */
    void (*open_select_list)(void *user_data, int32_t x, int32_t y, /* 0x00403C00 */
        int32_t count, int32_t group, int32_t text_base, uint8_t *target8,
        int16_t *target16, int32_t *target32, int32_t use, int32_t target_kind,
        uint8_t keep_items, void *on_choose, uint8_t in_editor, int32_t rows,
        int32_t heading);
    void (*save_region_bitmap)(void *user_data, int32_t region); /* 0x004DE2C0 */
    void (*no_operation)(void *user_data); /* 0x0051F780 */
} PharaohMenuSystemState;

void pharaoh_menu_request_escape(PharaohMenuSystemState *state);
void pharaoh_menu_help(PharaohMenuSystemState *state);
void pharaoh_menu_about(PharaohMenuSystemState *state);
void pharaoh_menu_open_editor_guide(PharaohMenuSystemState *state);
void pharaoh_menu_restart(PharaohMenuSystemState *state);
void pharaoh_menu_save_region_bitmap(PharaohMenuSystemState *state); /* 0x00403580 */
void pharaoh_menu_new_map_open(PharaohMenuSystemState *state); /* 0x00409540 */
void pharaoh_menu_custom_maps_open(PharaohMenuSystemState *state);
void pharaoh_menu_cycle_tooltips(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_warnings(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_autosave(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_pyramid_speedup(PharaohMenuSystemState *state);
void pharaoh_menu_toggle_classical_names(PharaohMenuSystemState *state);

#endif
