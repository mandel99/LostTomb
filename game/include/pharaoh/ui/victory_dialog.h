#ifndef PHARAOH_UI_VICTORY_DIALOG_H
#define PHARAOH_UI_VICTORY_DIALOG_H

#include <stdint.h>

#include "pharaoh/monuments/build_requirements.h"

enum PharaohVictoryState {
    PHARAOH_VICTORY_STATE_LOST = 0,
    PHARAOH_VICTORY_STATE_WON = 1
};

enum PharaohDefeatOptions {
    PHARAOH_DEFEAT_NEW_GAME = 1,
    PHARAOH_DEFEAT_REPLAY = 2,
    PHARAOH_DEFEAT_LOWER_DIFFICULTY = 3
};

typedef struct PharaohVictoryDialogState {
    int32_t origin_x;
    int32_t origin_y;
    int32_t screen_width;
    int32_t screen_height;
    uint8_t victory_state;
    int32_t focused_button;
    int8_t mission_id;
    int32_t scenario_mode;
    uint8_t campaign_mode;
    int32_t large_font;
    int32_t black_font;
    int32_t *panel_x;
    int32_t *panel_y;
    int32_t *view_x;
    int32_t *view_y;
    int32_t *view_width;
    int32_t *view_height;
    uint8_t *label_focused;     /* 0x00E2079A, set before each label */
} PharaohVictoryDialogState;

typedef struct PharaohVictoryDialogOperations {
    void *user_data;
    void (*draw_panel)(void *user_data, int32_t x, int32_t y,
        int32_t width_blocks, int32_t height_blocks);       /* 0x00536820 */
    void (*draw_large_label)(void *user_data, int32_t label,
        int32_t x, int32_t y, int32_t width_blocks, int32_t focused); /* 0x00536710 */
    void (*draw_language_centered)(void *user_data, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color);                      /* 0x004CCB30 */
    int32_t (*defeat_options)(void *user_data);            /* 0x004EA880 */
} PharaohVictoryDialogOperations;

/* Complete typed translations of native 0x004191F0 and 0x00419DB0. */
void pharaoh_victory_dialog_draw_background(
    PharaohVictoryDialogState *state,
    const PharaohVictoryDialogOperations *operations);
void pharaoh_victory_dialog_draw_foreground(
    PharaohVictoryDialogState *state,
    const PharaohVictoryDialogOperations *operations);

/* The current player's three monument slots, their building records and
   progress getters come from the monument requirements; the monument name
   is the slot's definition id. */
typedef struct PharaohVictoryMonumentState {
    PharaohMonumentBuildRequirements *monuments;
    int32_t panel_x;    /* 0x00F53DB8 */
    int32_t panel_y;    /* 0x00F53DB4 */
    int32_t black_font; /* 0x00F56F8C */
} PharaohVictoryMonumentState;

typedef struct PharaohVictoryMonumentOperations {
    void *user_data;
    void (*draw_language)(void *user_data, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color); /* 0x004CCBB0 */
} PharaohVictoryMonumentOperations;

/* Complete typed translation of native 0x004192B0. */
int32_t pharaoh_victory_count_finished_monuments(
    const PharaohVictoryMonumentState *state,
    const PharaohVictoryMonumentOperations *operations);

enum PharaohHighScoreResult {
    PHARAOH_HIGH_SCORE_NONE = 0,
    PHARAOH_HIGH_SCORE_CHEATED = 1,
    PHARAOH_HIGH_SCORE_NEW = 2,
    PHARAOH_HIGH_SCORE_OWN_KEPT = 3,
    PHARAOH_HIGH_SCORE_OWN_BEATEN = 4,
    PHARAOH_HIGH_SCORE_OTHER_BEATEN = 5,
    PHARAOH_HIGH_SCORE_OTHER_KEPT = 6
};

typedef struct PharaohVictoryScreenState {
    int32_t origin_x;
    int32_t origin_y;
    int32_t screen_width;
    int32_t screen_height;
    uint8_t victory_state;
    int32_t scenario_start_year;
    int32_t current_year;
    int32_t current_month;
    int32_t high_score_result;
    char *player_name;
    const char *previous_high_score_name;
    const char *mission_high_score_name;
    int32_t large_font;
    int32_t white_font;
    int32_t black_font;
    int32_t *text_width; /* 0x00E20778 */
    int32_t *text_height; /* 0x00E20774, the defeat text resets it */
    int32_t *panel_x;
    int32_t *panel_y;
    int32_t *view_x;
    int32_t *view_y;
    int32_t *view_width;
    int32_t *view_height;
} PharaohVictoryScreenState;

typedef struct PharaohVictoryScreenOperations {
    void *user_data;
    int32_t (*defeat_options)(void *user_data);
    int32_t (*victory_score)(void *user_data, int32_t months);
    int32_t (*transition_text_id)(void *user_data);
    int32_t (*rating_value)(void *user_data, int32_t rating_text);
    int32_t (*difficulty)(void *user_data);
    int32_t (*count_finished_monuments)(void *user_data);
    const char *(*language_string)(void *user_data, int32_t group,
        int32_t entry);
    void (*expand_event_text)(void *user_data, const char *source,
        char *destination, int32_t capacity);
    void (*draw_panel)(void *user_data, int32_t x, int32_t y,
        int32_t width_blocks, int32_t height_blocks);
    void (*draw_inner_panel)(void *user_data, int32_t x, int32_t y,
        int32_t width_blocks, int32_t height_blocks);
    void (*draw_language)(void *user_data, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color);
    void (*draw_language_centered)(void *user_data, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color);
    void (*draw_language_multiline)(void *user_data, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color);
    void (*draw_number)(void *user_data, int32_t value,
        int32_t x, int32_t y, int32_t font, int32_t color);
    void (*draw_text_multiline)(void *user_data, const char *text,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color);
} PharaohVictoryScreenOperations;

/* Complete typed translation of native 0x004194C0. Drawing operations update
   *text_width exactly as the native bitmap-text routines update gTextWidth. */
void pharaoh_victory_screen_draw(PharaohVictoryScreenState *state,
    const PharaohVictoryScreenOperations *operations);


/* One 0x1C-byte generic button record of a defeat dialog button table. */
typedef struct PharaohDefeatButton {
    uint8_t bytes[0x1c];
} PharaohDefeatButton;

/* housing_goal is the current player's cell 0x00EA6018 in its 0x49D8-byte
   player record. The tables are the dialog's native button records. */
typedef struct PharaohDefeatOptionState {
    uint8_t lost_by_population; /* 0x00EA17FC */
    uint8_t can_replay; /* 0x00EA1380 */
    int32_t housing_goal_enabled; /* 0x00784C48 */
    int32_t housing_goal;
    const PharaohDefeatButton *new_game_buttons; /* 0x005C6628 */
    const PharaohDefeatButton *replay_buttons; /* 0x005C6648 */
    const PharaohDefeatButton *lower_difficulty_buttons; /* 0x005C6680 */
} PharaohDefeatOptionState;

/* Native 0x004EA8D0: the button table of the defeat dialog
   (PharaohDefeatOptions names the three choices). */
const PharaohDefeatButton *pharaoh_defeat_options(
    const PharaohDefeatOptionState *state);

/* The victory dialog's "continue governing" and the dialogs' exit button.
   The player's record holds the reign extension at +0x1838 (active),
   +0x183C (months granted in all) and +0x1840 (months of this term). */
typedef struct PharaohVictoryContinueState {
    const int32_t *current_player;   /* 0x00EAAC28 */
    uint8_t *player_records;         /* 0x00EA4508, 0x49D8 bytes each */
    const int32_t *button_parameter; /* 0x00D3B198: 1 two years, 2 five */
    uint8_t *force_win;              /* 0x00E38DD8 */
    uint8_t *outcome;                /* 0x00E38DD9 */
    uint8_t *victory_cheated;        /* 0x00E38DD7 */
    uint8_t *current_window;         /* 0x00E38DDA */
    uint8_t *redraw_requested;       /* 0x00E38DCA */
    uint32_t *simulation_mode;       /* 0x00BC9694 */
    void *user_data;
    void (*estimate_salary)(void *user_data); /* 0x0045A970 */
    void (*show_main_menu)(void *user_data);  /* 0x004CB6A0 */
} PharaohVictoryContinueState;

void pharaoh_victory_continue_governing(
    const PharaohVictoryContinueState *state); /* 0x004EA770 */
void pharaoh_victory_exit_to_menu(
    const PharaohVictoryContinueState *state); /* 0x004EA7F0 */

#endif
