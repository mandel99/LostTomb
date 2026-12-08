#ifndef PHARAOH_UI_MAIN_MENU_OPEN_H
#define PHARAOH_UI_MAIN_MENU_OPEN_H

#include "pharaoh/runtime/file_loading.h"
#include "pharaoh/scenario/campaign_start.h"

typedef struct PharaohMainMenuWindowState {
    uint8_t campaign_period_open;     /* 0x00D3B189 */
    uint8_t menu_active;              /* 0x00D3B188 */
    uint8_t save_directory_has_files; /* 0x00D3B18A */
    uint8_t selected_save_available;  /* 0x00D3B18B */
    uint8_t active_window;            /* 0x00E38DDA */
    uint8_t redraw_requested;         /* 0x00E38DCA */
} PharaohMainMenuWindowState;

typedef struct PharaohMainMenuOpenOperations {
    void *user_data;
    PharaohReadOnlyFile *(*open_file)(void *user_data, const char *filename,
                                      const char *mode);
    int32_t (*close_file)(void *user_data, PharaohReadOnlyFile *file);
    int32_t (*count_matching_files)(void *user_data, const char *pattern,
                                    int32_t search_mode);
} PharaohMainMenuOpenOperations;

typedef struct PharaohMainMenuOpenContext {
    const PharaohCampaignIndex *campaign_index;
    PharaohMainMenuWindowState *state;
    const char *selected_save_filename;
    const char *save_directory;
    const PharaohMainMenuOpenOperations *operations;
} PharaohMainMenuOpenContext;

typedef struct PharaohMainMenuActionState {
    PharaohMainMenuWindowState *window_state;
    uint8_t *current_window_id;            /* 0x00E38DDA */
    uint8_t *redraw_requested;             /* 0x00E38DCA */
    uint32_t *selection_flag_605a3c;       /* 0x00605A3C */
    uint8_t *selection_flag_6de515;        /* 0x006DE515 */
    uint32_t *main_menu_field_7027ac;      /* 0x007027AC */
    uint32_t *main_menu_field_7027b0;      /* 0x007027B0 */
    uint32_t *campaign_mode_6fdc98;        /* 0x006FDC98 */
    uint32_t *campaign_mode_e38ebc;        /* 0x00E38EBC */
    uint32_t *map_mode_704dac;             /* 0x00704DAC */
    uint32_t *map_changed_704db0;          /* 0x00704DB0 */
    uint32_t *load_dialog_return_window;   /* 0x00D3B1BC */
} PharaohMainMenuActionState;

typedef struct PharaohMainMenuActionOperations {
    void *user_data;
    void (*stop_sound)(void *user_data); /* 0x0055F561, receiver 0x00E92BF8 */
    void (*load_selected_save)(void *user_data, const char *path); /* 0x004D5100 */
    int32_t (*has_campaign_history)(void *user_data); /* 0x0041BA80, receiver 0x006FDD08 */
    int32_t (*confirm_campaign_restart)(void *user_data); /* 0x00538CD0 */
    void (*open_map_selection)(void *user_data); /* 0x0041F870 */
    void (*open_saved_game_dialog)(void *user_data); /* 0x00402450 */
    void (*open_player_selection)(void *user_data); /* 0x00516BB0 */
} PharaohMainMenuActionOperations;

typedef struct PharaohMainMenuActionContext {
    PharaohMainMenuActionState *state;
    const PharaohMainMenuActionOperations *operations;
    const char *selected_save_path; /* 0x00700998 */
} PharaohMainMenuActionContext;

/* Native entry 0x004CB6A0. Updates menu availability and opens screen 0x30. */
void pharaoh_main_menu_window_show(const PharaohMainMenuOpenContext *context);

/* Native state-0x30 callbacks from table 0x005E0408, action IDs 0 through 4. */
void pharaoh_main_menu_action_continue(
    const PharaohMainMenuActionContext *context);
void pharaoh_main_menu_action_campaign(
    const PharaohMainMenuActionContext *context);
void pharaoh_main_menu_action_load_save(
    const PharaohMainMenuActionContext *context);
void pharaoh_main_menu_action_custom_maps(
    const PharaohMainMenuActionContext *context);
void pharaoh_main_menu_dispatch_action(
    const PharaohMainMenuActionContext *context, int32_t action);

#endif
