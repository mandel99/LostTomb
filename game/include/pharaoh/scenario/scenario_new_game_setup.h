#ifndef PHARAOH_SCENARIO_SCENARIO_NEW_GAME_SETUP_H
#define PHARAOH_SCENARIO_SCENARIO_NEW_GAME_SETUP_H

#include <stdint.h>
#include "pharaoh/events/event_queries.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/commerce/empire_city_init.h"

typedef void (*PharaohScenarioSetupStep)(void *user_data);

typedef struct PharaohScenarioPlayerInitContext {
    uint8_t *player_records; /* 0x00EA1870 */
    uint16_t *word_00ea186c; /* 0x00EA186C, the WORD store at 0x004E7D30 */
    uint32_t *flag_00ea1820; /* 0x00EA1820 */
} PharaohScenarioPlayerInitContext;

void pharaoh_scenario_player_custom_init(
    PharaohScenarioPlayerInitContext *context);

/* Native 0x004E9EE0 resets the god state of player record 1 (0x00EA6248),
 * a fixed address; the C takes that record. */
void pharaoh_scenario_player_gods_init(uint8_t *player);

typedef struct PharaohScenarioInvasionResetContext {
    PharaohScenarioEvent *events; /* 0x00785D74 */
    const int32_t *event_count; /* 0x00785D70 */
    uint8_t *invasion_search_flag; /* 0x0078A634 */
    int32_t *current_event_index; /* 0x005D9A40 */
    /* The original keeps them contiguous; this reconstruction stores each in
       its own saved chunk, so each cell is held on its own. */
    uint32_t *invasion_amounts[5]; /* 0x00D0562C, 0x00D05630, 0x00D05634, 0x00D05638, 0x00D0563C */
} PharaohScenarioInvasionResetContext;

void pharaoh_scenario_invasion_amounts_clear(
    PharaohScenarioInvasionResetContext *context);

typedef struct PharaohScenarioWalkerNameInitContext {
    /* Native DWORD range 0x00D05640–0x00D056E0, written high to low. Each
       DWORD is its own saved chunk here, and the chunks run in the opposite
       order to the native addresses, so the cells are held one by one and
       index 0 is 0x00D05640. */
    uint32_t *name_ids[41];
    /* Native CRT seed at 0x00604950. */
    PharaohCrtRandom *random; /* 0x00604950 */
} PharaohScenarioWalkerNameInitContext;

void pharaoh_scenario_walker_name_init(
    PharaohScenarioWalkerNameInitContext *context);

typedef struct PharaohScenarioRuntimeStateResetContext {
    /* 0x0078D7A0 and 0x0078D5C0 are native address ranges that this
       reconstruction splits over separate saved chunks - 0x0078D7BC, the
       current year, is one of them - so every cell the reset writes is held
       on its own. A NULL cell is one the storage does not carry. */
    uint32_t *words_78d7a0[17];   /* 0x0078D7A0+4x17 */
    uint32_t *words_78d5c0[12];   /* 0x0078D5C0+4x12 */
    uint32_t *word_78d78c;        /* 0x0078D78C */
    uint32_t *words_78d3ec[51];   /* 0x0078D3EC+4x51 */
    uint32_t *words_78d4b8[51];   /* 0x0078D4B8+4x51 */
} PharaohScenarioRuntimeStateResetContext;

void pharaoh_scenario_runtime_state_reset(
    const PharaohScenarioRuntimeStateResetContext *state);

typedef struct PharaohScenarioNewGameSetupContext {
    void *user_data;
    uint8_t *victory_state;
    uint8_t *victory_forced;
    uint8_t *victory_cheated;
    uint32_t *editor_construction_tool;
    PharaohScenarioPlayerInitContext *player_init;
    int32_t *current_player;
    uint8_t *player_flag_2;
    uint8_t *player_flag_3;
    PharaohScenarioSetupStep reset_steps_before_invasion[12];
    PharaohScenarioInvasionResetContext *invasion_reset;
    PharaohScenarioWalkerNameInitContext *walker_name_init;
    PharaohScenarioSetupStep reset_steps_after_walker_names[2];
    PharaohScenarioRuntimeStateResetContext *runtime_reset;
    const uint32_t *editor_mode;
    int32_t *current_climate;
    PharaohScenarioSetupStep editor_steps_before_city_init[2];
    PharaohEmpireCityInitContext *empire_city_init;
    PharaohScenarioSetupStep editor_step_after_city_init;
    PharaohWalkerReservedInitContext *walker_reserved_init;
    PharaohScenarioSetupStep initialize_custom_scenario;
    const char *current_player_name;
    char *player_name;
    uint8_t *player_name_initialized;
    const uint32_t *difficulty_index;
    const int32_t *difficulty_percentages;
    int32_t *player_treasury;
} PharaohScenarioNewGameSetupContext;


void pharaoh_scenario_new_game_setup(
    PharaohScenarioNewGameSetupContext *context);

#endif
