#ifndef PHARAOH_PLATFORM_WINDOWS_STARTUP_DISPATCH_H
#define PHARAOH_PLATFORM_WINDOWS_STARTUP_DISPATCH_H

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/platform/windows_smacker.h"
#include "pharaoh/runtime/startup_window_transition.h"
#include "pharaoh/runtime/text_input_state.h"
#include "pharaoh/scenario/campaign_records.h"
#include "pharaoh/ui/high_scores.h"
#include "pharaoh/ui/main_menu_open.h"
#include "pharaoh/ui/message_box.h"
#include "pharaoh/ui/briefing.h"
#include "pharaoh/ui/player_profile_actions.h"
#include "pharaoh/runtime/file_list.h"
#include "pharaoh/ui/load_save_actions.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/runtime/platform_measure_speed.h"

typedef struct PharaohWindowsStartupDispatch {
    PharaohWindowsStartupHost *host;
    PharaohWindowsSmacker smacker;
    PharaohSmackerMovieOpenOperations movie_open;
    PharaohSmackerVideoDrawOperations movie_draw;
    PharaohSmackerSurfaceDescription movie_lock_description;
    PharaohSmackerWindowVideoStopOperations movie_stop;
    PharaohSmackerWindowVideoState video;
    PharaohGraphicsRefreshState refresh;
    PharaohGraphicsRefreshOperations refresh_operations;
    PharaohPlatformMeasurementState platform_measurement;
    PharaohPlatformMeasurementOperations platform_measurement_operations;
    PharaohStartupWindowInputState input;
    PharaohWindowsGameInput game_input;
    PharaohStartupWindowDispatcherEntryState entry;
    PharaohStartupWindowTransitionContext transition;
    PharaohTimedWindowTransitionContext timed_transition;
    PharaohHighScoresState high_scores;
    PharaohHighScoreRecord high_score_records[PHARAOH_HIGH_SCORE_CAPACITY];
    PharaohHighScoresOperations high_scores_operations;
    PharaohMainMenuWindowState main_menu_window;
    PharaohMessageBoxState exit_message_box;
    PharaohFileList player_profile_files;
    PharaohPlayerSelectionState player_selection;
    char player_record_path[PHARAOH_PLAYER_PATH_BYTES];
    char player_directory_path[PHARAOH_PLAYER_PATH_BYTES];
    int32_t player_clicked_row; /* 0x00D3B198 for the family rows */
    PharaohTextInputState player_name_text_input;
    int32_t player_selection_return_window;
    char ui_feedback_countdown;
    PharaohFileList saved_game_files;
    int32_t saved_game_first_visible, saved_game_selected_row;
    uint8_t saved_game_error_countdown;
    /* Native cells of the load/save/delete dialog (window 13), used by the
       File rows 0x00402450/0x00402540/0x00402630 through their own owners. */
    PharaohFileSelectorState file_selector;
    PharaohLoadSaveActionsState load_save;
    int32_t saved_game_count;                 /* 0x006059F8 */
    /* Window 13's image buttons 0x005C79F0 (cancel, accept, up, down) and
       the input cells 0x00425990 uses with them. */
    PharaohImageButtonRecord file_dialog_buttons[4];
    PharaohImageButtonInputState file_dialog_button_input;
    /* The editor's map file dialog (window 16) over the same list cells: its
       image buttons 0x005C7A80 (accept, cancel, up, down) and 0x00F53F2C,
       which 0x00409580 and 0x00409830 clear and no native code reads. */
    PharaohImageButtonRecord map_dialog_buttons[4];
    uint32_t map_dialog_unread_cell;
    uint32_t saved_game_slot_6059ec;          /* 0x006059EC */
    uint32_t saved_game_slot_e36efc;          /* 0x00E36EFC */
    uint32_t file_dialog_tool_fallback;       /* stands in for 0x006059E8 out of game */
    uint8_t file_dialog_mode;                 /* 0x00D3B1C0: 0 save, 1 load, 2 delete */
    char file_dialog_directory[260];          /* 0x00EADEA4 */
    uint32_t file_dialog_name[16];            /* 0x00E37100 */
    uint32_t file_dialog_alternate_name[16];  /* 0x00E37078 */
    char file_dialog_last_name[64];           /* 0x00E370BC */
    /* Window 13 OK 0x00402720. The focus cells it clears have no other host
       owner yet, except 0x007056B8, which the city tooltip owns while a game
       is up; 0x007027B4 lives on the loaded scene, so a dispatch cell stands
       in for it out of game. */
    int32_t file_dialog_focus_7056c4, file_dialog_focus_7056c8;
    int32_t file_dialog_focus_7056b8, file_dialog_focus_7056c0;
    char file_dialog_replay_path[260];        /* 0x00700998 */
    uint8_t file_dialog_replay_fallback;      /* stands in for 0x007027B4 */
    char file_dialog_record_path[260];        /* 0x00EADDA0 */
    uint8_t file_dialog_save_reported;
    const char *file_dialog_secondary_text; /* 0x00E20764 */
    /* 0x00704C00: the map list and the 100 DWORDs after it (0x00704C1C),
       where 0x0041DF70 stores the campaign's mission indexes. */
    PharaohFileList custom_map_files;
    int32_t custom_map_mission_ids[100];
    PharaohFileListIndexContext custom_map_file_index;
    PharaohCustomMapSelectionState custom_map_selection;
    int32_t entry_results[4];
    int32_t mouse_x_ui, mouse_y_ui, input_mode, dialog_active;
    uint8_t left_press_active, right_press_active;
    uint8_t left_press_window, right_press_window;
    uint8_t left_pressed_this_frame, right_pressed_this_frame;
    uint8_t mouse_button_state;
    uint8_t exit_message_box_active, exit_post_close_requested;
    uint8_t front_menu_action_active, save_selection_mode;
    uint32_t front_menu_action_reset, continue_campaign_pending;
    uint32_t *menu_selection_flag_605a3c; /* the host's 0x00605A3C */
    uint32_t menu_field_7027ac;
    uint32_t menu_field_7027b0, menu_campaign_mode_6fdc98;
    uint32_t menu_campaign_mode_e38ebc, menu_map_mode_704dac;
    uint32_t menu_load_return_window;
    uint8_t menu_selection_flag_6de515;
    /* 0x006FDCB4: the briefing flag 0x00418510 clears before 0x004181E0.
       No other owner was found for it, so the dispatch holds the one cell. */
    uint8_t mission_briefing_flag_6fdcb4;
    char mission_advance_profile_path[260];                  /* 0x00EADDA0 */
    /* One report each for the replay row's unbound load owners. */
    uint8_t replay_load_reported, replay_map_reported;
    /* Set when a briefing starts from inside the mission frame; the runtime
       is released at the top of the next dispatch frame. */
    uint8_t mission_runtime_release_pending;
    uint8_t traced_window; /* diagnostic: last window written to the log */
    uint32_t message_box_display_unavailable, message_box_display_ready;
    /* The modal box 0x00538CD0 over the exit box's cells, for the owners
       that run it themselves while a game is up. */
    PharaohMessageBoxModalState modal_box;
    PharaohMessageBoxModalOperations modal_box_operations;
    /* The music fade 0x00F55B8C, speech fade 0x00F55B90 and music block
       0x00F55B94 of the speech screen in window 4 while no mission
       runtime holds them (the start of a briefing). */
    int32_t intermezzo_music_fade, intermezzo_speech_fade;
    int32_t intermezzo_special_music;
    uint32_t campaign_started;
    /* Receiver of the period intro playback: the dispatch itself. */
    void *campaign_intro_player;
    PharaohBriefingState briefing;
    struct PharaohWindowsMissionRuntime *mission_runtime;
    uint32_t timed_transition_next_window;
    int32_t timed_transition_deadline;
    int32_t timed_transition_started;
    int32_t menu_focused_button;
    int32_t main_menu_focused_button;
    int32_t campaign_menu_focused_button;
    int32_t map_selection_focused_button;
    int32_t map_selection_hovered_row;
    int32_t player_selection_focused_button;
    int32_t family_message_text_entry, family_message_previous_profile;
    uint8_t family_message_previous_window, family_message_button_count;
    uint8_t family_message_action, family_message_focused_button;
} PharaohWindowsStartupDispatch;

/* Binds the boot/video subset. The caller owns the menu contexts used after
   reaching state zero; this binding does not supply replacement menu logic. */
int32_t pharaoh_windows_startup_dispatch_bind(
    PharaohWindowsStartupDispatch *dispatch, PharaohWindowsStartupHost *host);
void pharaoh_windows_startup_dispatch_close(
    PharaohWindowsStartupDispatch *dispatch);
void pharaoh_windows_startup_dispatch_frame(void *user_data);
/* File rows 3..5 of the in-game menu: enter the saved-game dialog in the
   native mode (0 save, 1 load, 2 delete) through 0x00402450/40/630. */
/* The modes pharaoh_windows_startup_dispatch_open_file_dialog takes: the
   saved-game dialog's 0x00402540/0x00402450/0x00402630 and the editor File
   rows Load map 0x00409580 and Save map 0x00409830. */
typedef enum PharaohFileDialogOpenMode {
    FileDialogOpenSave = 0,
    FileDialogOpenLoad = 1,
    FileDialogOpenDelete = 2,
    FileDialogOpenMapLoad = 3,
    FileDialogOpenMapSave = 4
} PharaohFileDialogOpenMode;
void pharaoh_windows_startup_dispatch_open_file_dialog(
    PharaohWindowsStartupDispatch *dispatch, int32_t mode);
/* File row 2 of the in-game menu: native 0x00418510 over the campaign and
   scene cells this dispatch owns. */
void pharaoh_windows_startup_dispatch_mission_replay(
    PharaohWindowsStartupDispatch *dispatch);
void pharaoh_windows_startup_dispatch_mouse(
    PharaohWindowsStartupDispatch *dispatch, UINT message, LPARAM lparam);
void pharaoh_windows_startup_dispatch_character(
    PharaohWindowsStartupDispatch *dispatch, WPARAM character);
void pharaoh_windows_startup_dispatch_escape(
    PharaohWindowsStartupDispatch *dispatch);
/* The list scrolls of the saved-game/map file dialogs (0x00402980), the map
   selection (0x0041F460) and the player selection (0x00516890) over this
   dispatch's list state, as their arrow buttons run them; direction 0 moves
   up, 1 down. A changed list requests its redraw. */
void pharaoh_windows_startup_dispatch_scroll_file_list(
    PharaohWindowsStartupDispatch *dispatch, int32_t direction);
void pharaoh_windows_startup_dispatch_scroll_map_list(
    PharaohWindowsStartupDispatch *dispatch, int32_t direction);
void pharaoh_windows_startup_dispatch_scroll_player_list(
    PharaohWindowsStartupDispatch *dispatch, int32_t direction);

int32_t pharaoh_windows_startup_dispatch_diagnostic_begin_period(PharaohWindowsStartupDispatch *dispatch);
/* Diagnostic: opens the map selection as the front menu (custom maps) or
   the main menu (campaign missions) does, through 0x0041F870. */
void pharaoh_windows_startup_dispatch_diagnostic_open_map_selection(
    PharaohWindowsStartupDispatch *dispatch, int32_t campaign_mode);

/* The campaign unlock 0x0041BAE0 and profile save of Ctrl+Alt+F (0x0041D110)
   and the -debug Ctrl+A key. */
void pharaoh_windows_startup_host_unlock_campaign(PharaohWindowsStartupHost *host);
void pharaoh_windows_startup_host_save_profile(PharaohWindowsStartupHost *host);
#endif
