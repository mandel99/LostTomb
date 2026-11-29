#ifndef PHARAOH_SCENARIO_SCENARIO_LOAD_MAP_H
#define PHARAOH_SCENARIO_SCENARIO_LOAD_MAP_H

#include <stdint.h>

typedef void (*PharaohScenarioLoadStep)(void *user_data);

typedef struct PharaohScenarioLoadMapContext {
    void *user_data;
    PharaohScenarioLoadStep reset_before_load;
    void (*directory_capture)(void *user_data, char *buffer);
    void (*select_filename)(void *user_data, const char *source,
        char *destination, int32_t mode);
    void (*directory_restore)(void *user_data, char *buffer);
    const char *path_prefix;
    const char *filename_source;
    char *directory_buffer;
    char *selected_filename;
    int32_t (*load_map_file)(void *user_data, const char *path, int32_t mode);
    PharaohScenarioLoadStep after_file_load;
    const uint32_t *scenario_coordinates;
    uint32_t *active_coordinates;
    PharaohScenarioLoadStep initialize_map_position;
    int16_t *point_x;
    int16_t *point_y;
    uint32_t point_count;
    const int32_t *map_origin_x;
    const int32_t *map_origin_y;
    uint8_t (*valid_map_point)(void *user_data, int32_t x, int32_t y);
    void (*draw_text)(void *user_data, int32_t group, const char *text,
        int32_t x, int32_t y, int32_t argument, uint32_t color);
    const char *title;
    const char *description;
    const uint32_t *text_color;
    void (*set_scenario_id)(void *user_data, uint32_t scenario_id);
    const uint32_t *scenario_id;
    const uint32_t *editor_mode;
    PharaohScenarioLoadStep editor_prepare;
    const int16_t *editor_bounds;
    void (*editor_center)(void *user_data, int16_t x, int16_t y,
        int32_t argument);
    PharaohScenarioLoadStep final_steps[12];
} PharaohScenarioLoadMapContext;

void pharaoh_scenario_load_map(PharaohScenarioLoadMapContext *context);

#endif
