#ifndef PHARAOH_PLATFORM_WINDOWS_STARTUP_HOST_H
#define PHARAOH_PLATFORM_WINDOWS_STARTUP_HOST_H

#include "pharaoh/runtime/application_startup.h"
#include "pharaoh/runtime/application_window_startup.h"
#include "pharaoh/runtime/application_settings_shutdown.h"
#include "pharaoh/runtime/graphics_startup.h"
#include "pharaoh/runtime/startup_asset_loading.h"
#include "pharaoh/runtime/building_model_loading.h"
#include "pharaoh/runtime/figure_model_loading.h"
#include "pharaoh/runtime/tax_sentiment_model.h"
#include "pharaoh/runtime/trade_recommendations.h"
#include "pharaoh/runtime/event_reason_phrases.h"
#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/platform/windows_bink.h"
#include "pharaoh/runtime/status_log_format.h"
#include "pharaoh/scenario/campaign_start.h"
#include "pharaoh/scenario/campaign_file.h"
#include "pharaoh/scenario/campaign_records.h"
#include "pharaoh/scenario/campaign_profile_load.h"
#include "pharaoh/ui/high_scores.h"
#include "pharaoh/ui/main_menu_open.h"
#include "pharaoh/ui/message_box.h"
#include "pharaoh/ui/player_selection.h"
#include "pharaoh/ui/custom_map_selection.h"
#include "pharaoh/platform/windows_startup_files.h"
#include "pharaoh/platform/windows_sound.h"
#include "pharaoh/ui/briefing.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/runtime/file_media_root.h"
#include "pharaoh/runtime/file_directory_reset.h"
#include "pharaoh/platform/windows_crt_runtime.h"
#include "pharaoh/ui/briefing_hint.h"
#include "pharaoh/ui/rich_text.h"
#include "pharaoh/runtime/text_input_state.h"

enum { PHARAOH_WINDOWS_DEFAULT_NAME_CAPACITY = 4096 };
enum {
    PHARAOH_WINDOWS_STARTUP_IMAGE_CAPACITY = PHARAOH_SPRITE_MANAGER_IMAGE_COUNT,
    PHARAOH_WINDOWS_STARTUP_TAG_CAPACITY = 0x394
};

typedef struct PharaohWindowsStartupHost {
    PharaohFileReadOperations file_operations;
    PharaohFileSizeOperations file_size_operations;
    PharaohTextFileOperations text_operations;
    PharaohSettingsIniOperations ini_operations;
    PharaohStartupMediaProbeOperations media_operations;
    PharaohStatusLogAppendOperations log_append_operations;
    PharaohStatusLogFormatOperations log_format_operations;
    PharaohStatusLogAppendState log_append_state;
    PharaohStatusLogFormatState log_format_state;
    PharaohWindowsStartupFileStatus file_status;
    PharaohFileReadContext files;
    PharaohFileSizeContext file_size;
    PharaohSettingsLoadContext settings_context;
    PharaohTextLoadContext text_context;
    PharaohApplicationConfiguration configuration;
    PharaohGraphicsStartupState graphics;
    PharaohGraphicsStartupOperations graphics_operations;
    PharaohApplicationDirectoryOperations directory_operations;
    PharaohApplicationWindowOperations window_operations;
    PharaohApplicationWindowStartupOperations window_startup_operations;
    PharaohApplicationWindowStartupStorage window_startup;
    PharaohApplicationWindowStartupState window_startup_cells; /* into window_startup */
    /* Actual shared D3B364..384 values live in window_startup above. */
    PharaohRandomGeneratorContext game_random_generator;
    uint32_t game_random_pool[PHARAOH_RANDOM_POOL_LENGTH];
    int32_t game_random_pool_index;
    uint8_t game_random_ready; /* C binding readiness, not a Native global */
    PharaohGameDataLoadState game_data_state;
    PharaohGameDataLoadContext game_data;
    PharaohSpritePixelMemoryOperations sprite_memory_operations;
    PharaohSpritePixelLoadContext sprite_pixels;
    PharaohSpriteLibraryReadContext sprite_reader;
    PharaohSpriteLibraryLoadContext sprite_libraries;
    PharaohStartupAssetState asset_state;
    PharaohStartupAssetOperations startup_asset_operations;
    PharaohStartupAssetLoadContext startup_asset_context;
    PharaohBuildingModelLoadContext building_model_context;
    PharaohFigureModelLoadContext figure_model_context;
    PharaohModelTextOperations model_text_operations;
    PharaohModelTextLoad model_text;
    PharaohTaxSentimentModelLoadContext tax_model_context;
    PharaohTradeModelLoadContext trade_model_context;
    int32_t trade_recommendations[PHARAOH_TRADE_RECOMMENDATION_ROWS]
                                 [PHARAOH_TRADE_RECOMMENDATION_COLUMNS];
    PharaohCampaignFileOperations campaign_file_operations;
    PharaohEventReasonPhraseOperations event_reason_operations;
    PharaohEventReasonPhraseContext event_reason_context;
    PharaohEventReasonPhraseTable event_reason_table;
    PharaohBuildingModelTable building_models;
    PharaohHouseModelTable house_models;
    PharaohFigureModelTable figure_models;
    PharaohEnemyModelTable enemy_models;
    PharaohTaxSentimentModel tax_model;
    PharaohCampaign campaign;
    uint16_t campaign_profile_suffix[PHARAOH_CAMPAIGN_PROFILE_SUFFIX_WORDS];
    char startup_model_mismatch_text[160];
    PharaohSpriteLibraryResetState *loaded_libraries;
    PharaohSpriteImageRecord *sprite_images;
    PharaohSpriteTagRecord *sprite_tags;
    /* The read cursor 0x00D3B5F4 that 0x0053DFF0 advances over a
       library's pixel data; the libraries' pixel total is separate. */
    uint32_t sprite_pixel_cursor;
    uint8_t map_info[PHARAOH_MAP_INFO_SETTINGS_BYTES];
    PharaohWindowsBink bink;
    PharaohWindowsSound sound;
    PharaohVideoPlayerBackend bink_player;
    PharaohVideoLoopOperations video_loop;
    PharaohVideoOpenOperations video_open;
    PharaohWindowsVideoBlit video_blit;
    PharaohDigitalSoundDeviceState *video_sound_device;
    PharaohGraphicsWindowRect video_screen_bounds;
    PharaohVideoRuntimeState video_runtime;
    uint32_t video_transition_active;
    /* The window video 0x00538DC0 that in-game owners start, bound by the
       startup dispatch: its mode F54118 and the clear 0x004CF1C0. */
    void *window_video_user;
    int32_t *window_video_mode;
    void (*window_video_clear)(void *user_data);
    int32_t (*window_video_start)(void *user_data, const char *path, int32_t x, int32_t y,
        int32_t flags, int32_t return_window);
    /* The high-score table 0x00D38708 and the mission advance 0x00418640
       of window 0x33, bound by the startup dispatch. */
    PharaohHighScoresState *high_scores;
    const PharaohHighScoresOperations *high_scores_operations;
    void *mission_advance_user;
    void (*mission_advance)(void *user_data);
    /* 0x007027B4 and 0x00E37078 are single native globals; a mission scene
       is created per briefing, so they live here while no scene exists. */
    uint8_t game_is_replay;
    char scenario_name[64];
    /* 0x006FDCB8 (savings and best legions of the finished mission) and the
       special building positions 0x0070278C, which the next mission's start
       0x00418BF0 reads. */
    PharaohMissionCarryRecords mission_finished;
    PharaohMissionSpecialPositions special_positions;
    /* The defeat dialog: 0x004183D0 fills 0x00EA1380 before the dialog, which
       offers the replay 0x00418510 only when it is set. */
    uint8_t replay_available;
    void *mission_replay_user;
    void (*mission_replay)(void *user_data);
    uint8_t (*mission_replay_available)(void *user_data);
    /* 0x00700998: the path of the last replay autosave, which the startup
       dispatch owns (its file dialog reads it); the mission frame writes it. */
    char *replay_save_path;
    int32_t sprite_clip_left, sprite_clip_top, sprite_clip_right, sprite_clip_bottom;
    uint8_t sprite_clip_enabled;
    uint8_t shutdown_requested;
    uint8_t startup_video_started;
    uint8_t current_window_id;
    uint8_t game_frame_locked;
    uint8_t *game_frame_pixels;
    int32_t game_frame_pitch_bytes;
    uint8_t *game_frame_staging_pixels;
    size_t game_frame_staging_capacity;
    /* Set when a sprite was drawn straight onto the back surface outside a
       game frame (the window 4 backdrop 0x0041A850). The native keeps one back
       buffer, so the next game frame (window 0x33) draws over that image. */
    uint8_t game_frame_staging_stale;
    uint8_t *game_frame_destination_pixels;
    int32_t game_frame_destination_pitch_bytes;
    uint32_t game_frame_destination_bits;
    struct PharaohImageDrawContext *game_image_draw;
    struct PharaohWindowsCityUi *city_ui;
    struct PharaohWindowsGameInput *game_input;
    uint8_t *native_force_refresh; /* borrowed dispatch.refresh.force_refresh, E38DC8 */
    const uint32_t *platform_combined_elapsed_ms; /* 0x00E39104 */
    uint32_t city_scroll_requested; /* E38DCC; camera scroll request */
    /* The arrow-key scroll flags the window procedure 0x00414CD0 sets on
       every WM_KEYDOWN (0x00415A82 and its siblings); 0x004CF660 consumes them. */
    uint32_t key_scroll_east;  /* 0x00E92E2C, VK_RIGHT */
    uint32_t key_scroll_west;  /* 0x00E92E30, VK_LEFT */
    uint32_t key_scroll_south; /* 0x00E92E34, VK_DOWN */
    uint32_t key_scroll_north; /* 0x00E92E38, VK_UP */
    PharaohCampaignIndex campaign_index;
    uint32_t city_state_words[PHARAOH_CAMPAIGN_CITY_STATE_STRIDE_WORDS];
    PharaohSettingsFile settings;
    /* 0x00605A3C, the one cell of this DWORD: the front menu's custom-map
       arm 0x00418051 sets it to 1 and the replay row 0x004185DE clears it;
       the map and city code read 1 as the editor. */
    uint32_t editor_flag_605a3c;
    PharaohSettingsMenuIndexes menu_indexes;
    int16_t menu_index_cells[6];
    PharaohTextCatalogStorage text_storage;
    PharaohTextCatalog text_catalog;
    PharaohTextSelection text_selection;
    uint32_t bitmap_current_glyph;
    int32_t button_parameter,button_secondary_parameter; /* D3B198/D3B194 */
    /* Opens the main-menu window (native 004CB6A0), set by the startup dispatch. */
    void (*open_main_menu)(void *user_data);
    void *open_main_menu_user;
    PharaohTextInputState text_input;
    PharaohTextInputGlobals text_input_globals;
    PharaohBitmapTextDrawGlobals text_draw_globals; /* text_input.drawing */
    PharaohBitmapFont bitmap_fonts[8];
    int32_t bitmap_center_offset;
    /* Native number[256], encoded[100], wrapped-line[200], in address order. */
    char bitmap_text_buffers[256 + 100 + 200];
    PharaohStartupMediaDriveState media_drive;
    PharaohSettingsDefaultNameDestinations default_names;
    char default_name_1[PHARAOH_WINDOWS_DEFAULT_NAME_CAPACITY];
    char default_name_2[PHARAOH_WINDOWS_DEFAULT_NAME_CAPACITY];
    char default_name_3[PHARAOH_WINDOWS_DEFAULT_NAME_CAPACITY];
    char default_name_4[PHARAOH_WINDOWS_DEFAULT_NAME_CAPACITY];
    uint8_t campaign_status;
    uint32_t startup_finalization_flag;
    uint8_t detected_drive_letter;
    /* The native file-path scratch is one set of globals: the stored extension
       and the 40-byte fallback path 0x004CE100 reads, the CRT error cell and
       the startup directory the reset restores. One owner serves the startup
       dispatch and the mission runtime, which borrows these. */
    PharaohFilePathState file_path;
    PharaohCrtErrorState crt_error;
    uint32_t crt_dos_error;   /* the cells crt_error points at */
    int32_t crt_errno_value;
    /* The CRT descriptor table and heap globals the saved-game write runs
       on. One process owner, bound over the errno cells above. */
    PharaohWindowsCrtRuntime crt;
    PharaohFileMediaRootContext media_root;
    PharaohFileDirectoryResetContext directory_reset;
    char startup_directory[260];
    char startup_directory_detail[260];
    char media_root_path[263];
} PharaohWindowsStartupHost;

typedef struct PharaohWindowsBriefingRenderer {
    PharaohWindowsStartupHost *host;
    PharaohBriefingState *state;
    const uint32_t *campaign_mode;
    const PharaohBriefingHintContext *hint;
    const uint8_t *decimal_tail;
    PharaohBriefingMessage message;
    PharaohRichTextState text;
} PharaohWindowsBriefingRenderer;

/* Drawing endpoints only. Bind the real mission-entry load callback separately
 * before the first draw; renderer/contexts and text allocations remain live. */
void pharaoh_windows_startup_host_draw_image_buttons(
    PharaohWindowsStartupHost *host,int32_t x,int32_t y,
    PharaohImageButtonRecord *buttons,int32_t count);
/* The image draw 0x0053E590 on the sprite object 0x00F55BB0 outside a
   game frame: the same menu sprite path the briefing background takes. */
void pharaoh_windows_startup_host_draw_image(PharaohWindowsStartupHost *host,
    int32_t image,int32_t x,int32_t y);
/* 0x00539B20: the mission speech file under audio\voice\mission\ on the
   speech stream, at the speech volume. Returns 0 when speech is off, -1
   when the file is missing. */
int32_t pharaoh_windows_startup_host_play_mission_speech(
    PharaohWindowsStartupHost *host,const char *file);

void pharaoh_windows_startup_host_bind_briefing_renderer(
    PharaohWindowsBriefingRenderer *renderer,PharaohWindowsStartupHost *host,
    PharaohBriefingState *state,const uint32_t *campaign_mode,
    const PharaohBriefingHintContext *hint,const uint8_t *decimal_tail,
    PharaohBriefingOperations *operations);

/* Binds real Win32/CRT adapters to the native settings and text startup. */
PharaohApplicationConfigurationResult pharaoh_windows_startup_host_load(
    PharaohWindowsStartupHost *host);

/* Performs the native window and DirectDraw session setup after configuration.
   The clean preview intentionally uses windowed presentation at the saved
   display resolution. */
int32_t pharaoh_windows_startup_host_open_window(
    PharaohWindowsStartupHost *host, void *instance,
    PharaohApplicationWindowProcedure window_procedure);

/* Loads the startup DAT and SG3 assets with the typed game-data readers.
   Presentation of the loading screen remains a separate raster owner. */
int32_t pharaoh_windows_startup_host_load_assets(
    PharaohWindowsStartupHost *host);

/* Reads the native pre-intro model, campaign, trade and reason data while the
   final loading background is still presented. */
int32_t pharaoh_windows_startup_host_load_pre_intro_data(
    PharaohWindowsStartupHost *host);

/* Plays the native startup Bink after graphics and assets are initialized. */
int32_t pharaoh_windows_startup_host_play_intro(
    PharaohWindowsStartupHost *host);
int32_t pharaoh_windows_startup_host_play_movie(
    PharaohWindowsStartupHost *host, const char *filename,
    int32_t x, int32_t y);

/* Refreshes the primary-surface origin after native window-position messages. */
int32_t pharaoh_windows_startup_host_refresh_video_bounds(
    PharaohWindowsStartupHost *host);

/* Re-presents the last startup loading frame after a Win32 paint message. */
void pharaoh_windows_startup_host_present_loading(
    PharaohWindowsStartupHost *host);

void pharaoh_windows_startup_host_present_frame(
    PharaohWindowsStartupHost *host);

/* Loaded native font asset view (tags634..641); glyphs share host state. */
const PharaohBitmapFont *pharaoh_windows_startup_host_native_font(
    PharaohWindowsStartupHost *, int32_t tag);

/* Locks the existing native-format 16-bit offscreen surface once for a full
 * city frame. No menu sprite helper may run until end_game_frame. */
int32_t pharaoh_windows_startup_host_begin_game_frame(
    PharaohWindowsStartupHost *host, uint8_t **pixels, int32_t *pitch_bytes);
void pharaoh_windows_startup_host_end_game_frame(
    PharaohWindowsStartupHost *host);

/* The caret 0x00537140 of the active text field (cheat prompt, file names). */
void pharaoh_windows_startup_host_draw_text_caret(PharaohWindowsStartupHost *host,
    int32_t x, int32_t y, uint16_t color);

/* Debug-only F12 capture target: writes the fully composed 16-bit backbuffer
   as a BMP without changing the presentation path. */
int32_t pharaoh_windows_startup_host_capture_frame(
    PharaohWindowsStartupHost *host, const char *path);

/* Ends loading before UpdateWindow or a video loop can process paint messages. */
void pharaoh_windows_startup_host_finish_loading(
    PharaohWindowsStartupHost *host);
/* NULL until the real startup4CDD60 producer has completed. */
const PharaohRandomGeneratorContext *pharaoh_windows_startup_host_game_random(
    PharaohWindowsStartupHost *host);

/* Presents the SG3 logo/front-menu background at the logical UI origin.
   Foreground menu widgets remain with their own renderer. */
void pharaoh_windows_startup_host_draw_boot_background(
    PharaohWindowsStartupHost *host, uint8_t window_id);

/* The full-screen pictures and the notice of the windows 0x37..0x3A
   (0x00417E80/0x00417EB0/0x00417EE0/0x00417F10). */
void pharaoh_windows_startup_host_draw_end_picture(
    PharaohWindowsStartupHost *host, uint8_t window_id);
void pharaoh_windows_startup_host_draw_boot_foreground(
    PharaohWindowsStartupHost *host, int32_t focused_button);
void pharaoh_windows_startup_host_draw_player_selection(
    PharaohWindowsStartupHost *host,
    const PharaohPlayerSelectionState *selection, int32_t focused_button);
void pharaoh_windows_startup_host_draw_player_name_input(
    PharaohWindowsStartupHost *host,
    const PharaohPlayerSelectionState *selection,
    int32_t list_button_focused);
void pharaoh_windows_startup_host_draw_player_name_choices(
    PharaohWindowsStartupHost *host,
    const PharaohPlayerSelectionState *selection, int32_t focused_button);
void pharaoh_windows_startup_host_draw_family_message(
    PharaohWindowsStartupHost *host, int32_t text_entry,
    int32_t button_count, int32_t focused_button);
/* WindowDisplayConfirm: the background 0x00534540 and the OK button
   0x005345A0, focused when focused_button is 1. */
void pharaoh_windows_startup_host_draw_display_confirmation(
    PharaohWindowsStartupHost *host, PharaohRichTextState *word_metrics,
    int32_t focused_button);
void pharaoh_windows_startup_host_draw_main_menu(
    PharaohWindowsStartupHost *host, const PharaohMainMenuWindowState *state,
    const char *player_name, int32_t focused_button);
void pharaoh_windows_startup_host_draw_campaign_menu(
    PharaohWindowsStartupHost *host, const char *player_name,
    int32_t selected_period,
    int32_t latest_period, int32_t campaign_mode,
    int32_t focused_button);
void pharaoh_windows_startup_host_draw_custom_map_list(
    PharaohWindowsStartupHost *host, const char *player_name,
    const PharaohCustomMapSelectionState *selection, int32_t campaign_mode,
    int32_t returns_to_front_menu, int32_t map_mode,
    int32_t focused_button, int32_t hovered_row);
/* Native 0x004C8070 over the host's live glyph and sprite leaves, for a
   caller that owns the rich-text metrics (clip: left, top, right, bottom).
   Returns the line count the draw produced. */
struct PharaohRichTextState;
int32_t pharaoh_windows_startup_host_draw_rich_text(PharaohWindowsStartupHost *host,
    struct PharaohRichTextState *rich,const uint8_t *text,int32_t x,int32_t y,
    int32_t width,int32_t calculate,int32_t flags,int32_t normal_font,
    int32_t link_font,int32_t scroll,int32_t viewport_lines,const int32_t clip[4]);
/* The sprite and glyph leaves of 0x004C8070 for a caller that sets the shared
   state's fonts, scroll and colour itself (the active tooltip 0x004CABD0). */
struct PharaohRichTextOperations;
void pharaoh_windows_startup_host_rich_text_operations(PharaohWindowsStartupHost *host,
    struct PharaohRichTextState *rich,struct PharaohRichTextOperations *operations);

/* Native 0x00532340 (window 13). dialog_mode is the native 0x00D3B1C0 cell
   (0 save, 1 load, 2 delete), notice_countdown the 0x00D3B1B3 byte the draw
   decrements, name_field 0x00E37100, buttons the table 0x005C79F0 and
   scroll_mode 0x006059EC. */
void pharaoh_windows_startup_host_draw_saved_game_list(
    PharaohWindowsStartupHost *host, const PharaohFileList *files,
    int32_t first_visible, int32_t hovered_row, int32_t dialog_mode,
    uint8_t *notice_countdown, const char *name_field,
    PharaohImageButtonRecord *buttons, int32_t scroll_mode);
/* Native 0x005325F0 (window 16, the editor's map file dialog) over the same
   list cells: the names without their extension, the title by dialog_mode
   (0 save, 1 load), name_field 0x00E37078 and buttons the table 0x005C7A80. */
void pharaoh_windows_startup_host_draw_map_file_list(
    PharaohWindowsStartupHost *host, const PharaohFileList *files,
    int32_t first_visible, int32_t hovered_row, int32_t dialog_mode,
    uint8_t *notice_countdown, const char *name_field,
    PharaohImageButtonRecord *buttons, int32_t scroll_mode);
int32_t pharaoh_windows_startup_host_draw_message_box(
    PharaohWindowsStartupHost *host, PharaohMessageBoxState *state,
    const char *title, const char *body, uint32_t type);
void pharaoh_windows_startup_host_bind_high_scores(
    PharaohWindowsStartupHost *host, PharaohHighScoresOperations *operations);

#endif
