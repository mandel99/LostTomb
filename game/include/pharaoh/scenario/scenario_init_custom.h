#ifndef PHARAOH_SCENARIO_SCENARIO_INIT_CUSTOM_H
#define PHARAOH_SCENARIO_SCENARIO_INIT_CUSTOM_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/city/labor_types.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/commerce/empire_city_init.h"
#include "pharaoh/map/road_network_types.h"

typedef void (*PharaohScenarioInitStep)(void *user_data);

typedef struct PharaohScenarioInitCustomContext {
    void *user_data;
    int32_t *current_player; /* 0x00EAAC28 */
    PharaohScenarioInitStep load_map; /* 0x004DE600 */
    void (*normalize_scenario_data)(void *user_data, const void *source,
        void *destination, uint32_t byte_count); /* 0x0040F860 */
    void *scenario_data; /* 0x007848D8 */
    const uint32_t *editor_mode; /* 0x00605A3C */
    int16_t *river_entry_exit; /* 0x00784C8C */
    void (*set_river_entry)(void *user_data, int16_t x, int16_t y,
        int32_t enabled); /* 0x004BBD40 */
    PharaohScenarioInitStep post_load_steps[4]; /* 0x005178B0 0x00517370 0x00517660 0x005178E0 */
    uint16_t *exit_coordinates; /* 0x00784C64 */
    uint16_t *quake_coordinates; /* 0x00784C68 */
    const uint32_t *map_width; /* 0x00BCA2D0 */
    const uint32_t *map_height; /* 0x00BCA2D4 */
    const uint32_t *map_grid_start; /* 0x00BCA2D8 */
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    PharaohEmpireCityInitContext *empire_city_init;
    const uint32_t *difficulty_index; /* 0x00E39080 */
    const int32_t *difficulty_percentages; /* 0x005D1960 */
    const int32_t *initial_funds; /* 0x007848F8 */
    const int16_t *scenario_start_year; /* 0x007848D8 */
    const int16_t *scenario_climate; /* 0x007848DC */
    const uint32_t *housing_goal_enabled; /* 0x00784C48 */
    const int32_t *housing_goal_years; /* 0x00784C4C */
    const uint32_t *monument_goal_enabled; /* 0x00784C50 */
    const int32_t *monument_goal_years; /* 0x00784C54 */
    int32_t *current_year; /* 0x0078D7BC */
    int32_t *maximum_year; /* 0x0078D7B8 */
    int32_t *current_climate; /* 0x00784F10 */
    PharaohScenarioInitStep reset_scenario_records; /* 0x00444B10 */
    const int16_t *scroll_by_climate; /* 0x007843D8 */
    uint32_t scroll_climate_stride;
    int32_t *scroll_x; /* 0x00775910 */
    int32_t *scroll_y; /* 0x0077590C */
    PharaohScenarioInitStep final_steps[3]; /* 0x00442800 0x00404350 0x004051A0 */
} PharaohScenarioInitCustomContext;

void pharaoh_scenario_init_custom(PharaohScenarioInitCustomContext *context);

#endif
