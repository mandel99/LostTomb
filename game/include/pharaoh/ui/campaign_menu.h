#ifndef PHARAOH_UI_CAMPAIGN_MENU_H
#define PHARAOH_UI_CAMPAIGN_MENU_H

#include "pharaoh/runtime/timed_window_transition.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/briefing.h"
#include "pharaoh/ui/bitmap_font.h"
#include "pharaoh/ui/label_text.h"
#include "pharaoh/ui/main_menu.h"
#include "pharaoh/ui/token_expansion.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/scenario/campaign_start.h"

#include <stdint.h>

typedef struct PharaohCampaignMenuState {
    uint8_t *current_window_id; /* 0x00E38DDA */
    uint8_t *redraw_requested; /* 0x00E38DCA */
    uint32_t *selected_period; /* 0x007027AC */
    uint32_t *latest_period; /* 0x007027B0 */
    uint32_t *campaign_mode; /* 0x006FDC98, PharaohCampaignMenuMode */
    uint32_t *map_list; /* 0x00704DB0 */
    uint32_t *returns_to_front_menu; /* 0x00605A3C */
    uint8_t *selection_flag; /* 0x006DE515 */
    uint32_t *map_mode; /* 0x00704DAC */
    uint32_t *campaign_started; /* 0x005D2A2C */
    int8_t *mission_id; /* 0x00E38EA8 */
    uint8_t *selection_kind; /* 0x007027B4 */
    uint32_t *scenario_mode; /* 0x00E38EBC */
    const int32_t *video_memory; /* 0x00E38EDC: high-resolution intro above 0xE8 */
    const int32_t *screen_width; /* 0x00E38DB0 */
    const int32_t *screen_height; /* 0x00E38DAC */
    void *const *video_player; /* 0x006FDC54 */
    /* Low and high resolution intro movie of each of the five periods
       (pharaoh_campaign_period_movies). */
    const char *const (*period_movies)[2];
} PharaohCampaignMenuState;

typedef struct PharaohCampaignMenuRenderRecord {
    PharaohMenuRect rect;
    int16_t unknown_08_19[6];
    int32_t period_id;
    int16_t unknown_24_27[2];
} PharaohCampaignMenuRenderRecord;

typedef struct PharaohCampaignMenuDrawContext {
    PharaohCampaignMenuState *menu_state;
    PharaohImageDrawContext *image_draw;
    PharaohTextSelection *text_selection;
    const char **current_text_00e20768;
    const PharaohTokenExpansionEntry *token_entries;
    const PharaohTokenExpansionOperations *token_operations;
    const uint8_t *glyph_map;
    PharaohBitmapTextDrawState *text_draw_state;
    PharaohRichTextState *wrapped_word_metrics;
    uint8_t *line_buffer_00e3439c; /* 0x00E3439C */
    int32_t *maximum_width_00e2076c; /* 0x00E2076C */
    const PharaohBitmapFont *font_00f56fb4;
    const PharaohBitmapFont *font_00f56fbc;
    const PharaohBitmapFont *font_00f56f94;
    const PharaohBitmapFont *font_00f56f8c;
    const PharaohBitmapFont *font_00f56fa4;
    int32_t *center_offset_00e20770; /* 0x00E20770 */
    uint32_t *reset_flag_00d3b504; /* 0x00D3B504 */
    const PharaohMenuRenderer *menu_renderer;
    const PharaohLabelRenderer *label_renderer;
    const PharaohCampaignMenuRenderRecord *geometry_0057be78; /* 0x0057BE78 */
    uint8_t *menu_redraw_flag_00e38dc9; /* 0x00E38DC9 */
    uint8_t *window_redraw_request; /* 0x00E38DCA */
    uint32_t *text_format_mode_00784f0c; /* 0x00784F0C */
    int32_t *screen_origin_x_00e38da8; /* 0x00E38DA8 */
    int32_t *screen_origin_y_00e38da4; /* 0x00E38DA4 */
    int32_t *screen_width_00e38db0; /* 0x00E38DB0 */
    int32_t *screen_height_00e38dac; /* 0x00E38DAC */
    int32_t *selected_row_007056c8; /* 0x007056C8 */
    int32_t *title_image_base_00f55c94; /* 0x00F55C94 */
    int32_t *period_image_base_00f57314; /* 0x00F57314 */
    int32_t *font_id_00f56fb4; /* 0x00F56FB4 */
    int32_t *font_id_00f56fbc; /* 0x00F56FBC */
    int32_t *font_id_00f56f94; /* 0x00F56F94 */
    int32_t *font_id_00f56f8c; /* 0x00F56F8C */
    int32_t *font_id_00f56fa4; /* 0x00F56FA4 */
    int32_t *layout_x_00d3b56c; /* 0x00D3B56C */
    int32_t *layout_y_00d3b568; /* 0x00D3B568 */
    int32_t *layout_width_00d3b574; /* 0x00D3B574 */
    int32_t *layout_height_00d3b570; /* 0x00D3B570 */
} PharaohCampaignMenuDrawContext;

_Static_assert(sizeof(PharaohCampaignMenuRenderRecord) == 0x1c,
    "native campaign menu geometry stride");

/* The period intro movies the native 0x0041BB70 names inline. */
extern const char *const pharaoh_campaign_period_movies[5][2];

typedef struct PharaohCampaignMenuOperations {
    void *user_data;
    void (*show_individual_missions)(void *user_data); /* 0x0041F870 */
    /* Video player method on the player object (thiscall). */
    int32_t (*play_video)(void *player, const char *path, int32_t x,
        int32_t y); /* 0x00413580 */
    void (*start_campaign)(void *user_data, uint32_t period); /* 0x00417DD0 */
    void (*begin_briefing)(void *user_data); /* 0x004181E0 */
} PharaohCampaignMenuOperations;

typedef struct PharaohCampaignBriefingContext {
    const PharaohCampaignIndex *index;            /* 0x006FDD08 */
    const PharaohSettingsFile *settings;          /* 0x00E38E58 */
    uint32_t is_custom_scenario;                  /* 0x00E38EBC */
    PharaohTimedWindowTransitionStartContext transition;
    PharaohBriefingState *briefing;
} PharaohCampaignBriefingContext;

/* Complete typed C translations of native 0x0041BA00, 0x0041BAD0 and
   0x0041BB30. */
int32_t pharaoh_campaign_menu_period_valid(int32_t period);
uint32_t pharaoh_campaign_menu_period_lock_mask(uint32_t period);
int32_t pharaoh_campaign_menu_image_button_count(
    uint32_t campaign_mode, uint32_t selected_period,
    uint32_t latest_period);
/* State helper used by the reconstructed period-button callbacks. */
void pharaoh_campaign_menu_select_period(
    PharaohCampaignMenuState *state, uint32_t period);

/* Typed logical callbacks 0x0041C310 and 0x0041C350. */
int32_t pharaoh_campaign_menu_open_individual_missions(
    PharaohCampaignMenuState *state,
    const PharaohCampaignMenuOperations *operations);
int32_t pharaoh_campaign_menu_open_campaigns(
    PharaohCampaignMenuState *state);

/* Complete typed translation of Pharaoh.exe 0x0041BE10. */
void pharaoh_campaign_menu_draw(const PharaohCampaignMenuDrawContext *context);

/* Complete typed translation of Pharaoh.exe 0x0041C2D0. */
void pharaoh_campaign_menu_draw_background(PharaohImageDrawContext *drawing,
    int32_t image, int32_t origin_x, int32_t origin_y,
    int32_t *loading_progress, uint8_t *menu_redraw);

/* Typed logical callback 0x0041BB70 with explicit child operations. */
void pharaoh_campaign_menu_start_selected(
    PharaohCampaignMenuState *state,
    const PharaohCampaignMenuOperations *operations);

/* Complete typed C translations of native 0x00418140 and 0x004181E0. */
int32_t pharaoh_campaign_briefing_message_id(
    const PharaohCampaignIndex *index, const PharaohSettingsFile *settings,
    uint32_t campaign_mode);
void pharaoh_campaign_begin_briefing(
    const PharaohCampaignBriefingContext *context);

#endif
