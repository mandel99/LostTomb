#ifndef PHARAOH_SCENARIO_SCENARIO_START_MISSION_H
#define PHARAOH_SCENARIO_SCENARIO_START_MISSION_H

#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/scenario/campaign_start.h"
#include "pharaoh/scenario/tutorial_rules.h"
#include "pharaoh/scenario/scenario_init_custom.h"
#include "pharaoh/ui/build_menu.h"

#include <stdbool.h>
#include <stdint.h>



typedef void (*PharaohScenarioStartStep)(void *user_data);

enum { PHARAOH_TUTORIAL_MENU_BUTTON_COUNT = 12 };
/* The native loops walk sidebar table 0 (0x005C7388): the category at +4
 * selects the menu and the byte at +3 flags new items. */
typedef struct PharaohTutorialMenuCountsContext {
    PharaohBuildMenuContext *build_menu;
    int32_t *stored_item_counts; /* 0x006FDC58 */
} PharaohTutorialMenuCountsContext;

/* Native entries 0x00417A70 and 0x00417AA0. */
void pharaoh_tutorial_menu_counts_store(
    const PharaohTutorialMenuCountsContext *context);
void pharaoh_tutorial_menu_counts_compare(
    const PharaohTutorialMenuCountsContext *context);

typedef struct PharaohScenarioStartMissionContext {
    void *user_data;
    const char *path_prefix;
    PharaohSettingsFile *settings;
    uint8_t *game_is_replay;
    uint8_t *tutorial_legions_message_posted;
    PharaohScenarioStartStep reset_native_pairs;
    bool (*map_exists)(void *user_data, char *path);
    void (*setup_new_game)(void *user_data,char *path);
    int32_t (*load_campaign_mission)(void *user_data, int32_t package_index,
        int32_t skip_initialize);
    uint8_t *current_window_id;
    uint8_t *window_redraw_requested;
    char *player_name_destination;
    int32_t *current_player;
    PharaohScenarioPlayerRuntime *players;
    const int32_t *difficulty_percentages;
    const int32_t *starting_favor_by_difficulty;
    const int32_t *salary_by_rank;
    const int16_t *scenario_initial_rank;
    const PharaohCampaignIndex *campaign_index;
    uint32_t *tutorial_first_mission;
    uint32_t *tutorial_first_five;
    uint32_t *tutorial_ready_flags[7];
    const PharaohTutorialRule *tutorial_rules;
    uint32_t tutorial_rule_count;
    uint8_t *tutorial_flags_a;
    uint32_t tutorial_flags_a_count;
    uint8_t *tutorial_flags_b;
    uint32_t tutorial_flags_b_count;
    PharaohScenarioStartStep final_steps[4];
    uint8_t *scenario_animation_flag;
    PharaohScenarioStartStep initialize_walker_actions;
    void *campaign_load_user_data; /* NULL retains user_data. */
    void *steps_user_data; /* NULL retains user_data for reset/final/profile. */
} PharaohScenarioStartMissionContext;

void pharaoh_scenario_start_mission(
    PharaohScenarioStartMissionContext *context, const char *name,
    char force_campaign);

#endif
