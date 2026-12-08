#ifndef PHARAOH_UI_HIGH_SCORES_H
#define PHARAOH_UI_HIGH_SCORES_H

#include <stddef.h>
#include <stdint.h>
#include "pharaoh/scenario/campaign_file.h"

enum {
    PHARAOH_HIGH_SCORE_CAPACITY = 100,
    PHARAOH_HIGH_SCORE_FAMILY_CAPACITY = 32,
    PHARAOH_HIGH_SCORE_MISSION_CAPACITY = 50,
    PHARAOH_HIGH_SCORE_VISIBLE_ROWS = 20
};

typedef struct PharaohHighScoreRecord {
    int32_t score;
    int32_t mission;
    char family[PHARAOH_HIGH_SCORE_FAMILY_CAPACITY];
    int32_t detail[6];
    int32_t difficulty;
    int32_t unknown_44;
    int32_t valid;
} PharaohHighScoreRecord;

typedef struct PharaohHighScoresState {
    PharaohHighScoreRecord *records; /* 0x00D38708, PHARAOH_HIGH_SCORE_CAPACITY records */
    const char (*mission_names)[PHARAOH_HIGH_SCORE_MISSION_CAPACITY]; /* 0x006FF60C */
    int32_t record_count; /* 0x00700994 */
    int32_t valid_count; /* 0x00D3A4BC */
    int32_t first_visible; /* 0x00D3A4B8 */
    int32_t origin_x; /* 0x00E38DA8 */
    int32_t origin_y; /* 0x00E38DA4 */
    int32_t panel_image_base; /* 0x00F56494 */
    int32_t scroll_button_image_base;
    int32_t focused_button;
    int32_t title_font; /* 0x00F56FB4 */
    int32_t normal_font; /* 0x00F56F8C */
    int32_t small_font; /* 0x00F56F84 */
    int32_t empty_font; /* 0x00F56F94 */
    uint8_t *redraw_request; /* 0x00E38DCA */
    uint8_t *current_window_id; /* 0x00E38DDA */
    int32_t *text_cursor_x; /* 0x00E20778 */
    const char *score_suffix; /* 0x0057C048, one space */
} PharaohHighScoresState;

typedef struct PharaohHighScoresOperations {
    void *user_data;
    int32_t (*read_records)(void *user_data, const char *path,
        void *destination, size_t byte_count);
    void (*draw_panel)(void *user_data, int32_t x, int32_t y,
        int32_t width_blocks, int32_t height_blocks); /* 0x00536820 */
    void (*draw_inner_panel)(void *user_data, int32_t x, int32_t y,
        int32_t width_blocks, int32_t height_blocks); /* 0x00536A30 */
    void (*draw_centered_language)(void *user_data, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color); /* 0x004CCB30 */
    int32_t (*draw_language)(void *user_data, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color); /* 0x004CCBB0 */
    void (*draw_text)(void *user_data, const char *text, int32_t x,
        int32_t y, int32_t font, int32_t color); /* 0x004CC770 */
    void (*draw_number)(void *user_data, int32_t value, int32_t prefix,
        const char *suffix, int32_t x, int32_t y, int32_t font,
        int32_t color); /* 0x004CCE00 */
    void (*draw_sprite)(void *user_data, int32_t image, int32_t x, int32_t y); /* 0x0053E590, receiver 0x00F55BB0 */
} PharaohHighScoresOperations;

typedef struct PharaohHighScoresInput {
    int32_t cursor_x;
    int32_t cursor_y;
    uint8_t left_pressed;
    uint8_t left_down;
    uint8_t right_released;
} PharaohHighScoresInput;

/* Native 0x004C5880 and 0x004C5920. */
int32_t pharaoh_high_scores_read(PharaohHighScoresState *state,
    const PharaohHighScoresOperations *operations, const char *path);
int32_t pharaoh_high_scores_load(PharaohHighScoresState *state,
    const PharaohHighScoresOperations *operations, const char *path);
/* Native high-score rows share the campaign mission-name table and count. */
void pharaoh_high_scores_bind_campaign(PharaohHighScoresState *state,
    const PharaohCampaign *campaign);

/* Native 0x004C5400, 0x004C5450, 0x004C54C0 and 0x004C5660. */
void pharaoh_high_scores_scroll_button(PharaohHighScoresState *state,
    int32_t action);
void pharaoh_high_scores_draw_scroll_thumb(
    const PharaohHighScoresState *state,
    const PharaohHighScoresOperations *operations);
void pharaoh_high_scores_draw_rows(const PharaohHighScoresState *state,
    const PharaohHighScoresOperations *operations);
void pharaoh_high_scores_draw_background(PharaohHighScoresState *state,
    const PharaohHighScoresOperations *operations);
/* The scroll image buttons of the window's foreground table (native
   0x005E01D0), drawn by the foreground pass after the background. */
void pharaoh_high_scores_draw_foreground(const PharaohHighScoresState *state,
    const PharaohHighScoresOperations *operations);

/* Native 0x004C57D0 and the complete state-0x53 input branch. */
int32_t pharaoh_high_scores_drag_scrollbar(PharaohHighScoresState *state,
    const PharaohHighScoresInput *input);
int32_t pharaoh_high_scores_handle_input(PharaohHighScoresState *state,
    const PharaohHighScoresInput *input);

#endif
