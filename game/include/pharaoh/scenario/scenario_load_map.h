#ifndef PHARAOH_SCENARIO_SCENARIO_LOAD_MAP_H
#define PHARAOH_SCENARIO_SCENARIO_LOAD_MAP_H

#include <stdint.h>

typedef void (*PharaohScenarioLoadStep)(void *user_data);

typedef struct PharaohScenarioLoadMapContext {
    void *user_data;
    PharaohScenarioLoadStep reset_before_load; /* 0x0046FA40 */
    void (*directory_capture)(void *user_data, char *buffer); /* 0x004CE3A0 */
    void (*select_filename)(void *user_data, const char *source,
        char *destination, int32_t mode); /* 0x004CBEA0 */
    void (*directory_restore)(void *user_data, char *buffer); /* 0x004CE3C0 */
    const char *path_prefix; /* 0x0057626C */
    const char *filename_source; /* 0x00576274 */
    char *directory_buffer; /* 0x00E37078 */
    char *selected_filename; /* 0x00E38AEC */
    int32_t (*load_map_file)(void *user_data, const char *path, int32_t mode); /* 0x004D5820 */
    PharaohScenarioLoadStep after_file_load; /* 0x00444A80 */
    const uint32_t *scenario_coordinates; /* 0x00784904 */
    uint32_t *active_coordinates; /* 0x00BCA2D0 */
    PharaohScenarioLoadStep initialize_map_position; /* 0x0046F7B0 */
    int16_t *point_x; /* 0x00784BC0 */
    int16_t *point_y; /* 0x00784BE0 */
    uint32_t point_count;
    const int32_t *map_origin_x; /* 0x00BCA2E8 */
    const int32_t *map_origin_y; /* 0x00BCA2EC */
    uint8_t (*valid_map_point)(void *user_data, int32_t x, int32_t y); /* 0x0046F930 */
    void (*draw_text)(void *user_data, int32_t group, const char *text,
        int32_t x, int32_t y, int32_t argument, uint32_t color); /* 0x004CC560 */
    const char *title; /* 0x00784914 */
    const char *description; /* 0x00784954 */
    const uint32_t *text_color; /* 0x00F56F84 */
    void (*calculate_lookup)(void *user_data, int32_t orientation,
        int32_t argument); /* 0x00430530 */
    const uint32_t *orientation; /* 0x00E94E04 */
    const uint32_t *editor_mode; /* 0x00605A3C */
    PharaohScenarioLoadStep editor_prepare; /* 0x004BB090 */
    const int16_t *editor_bounds; /* 0x00784C8C */
    void (*editor_center)(void *user_data, int16_t x, int16_t y,
        int32_t argument); /* 0x004BBD40 */
    PharaohScenarioLoadStep final_steps[12];
} PharaohScenarioLoadMapContext;

void pharaoh_scenario_load_map(PharaohScenarioLoadMapContext *context);

#endif
