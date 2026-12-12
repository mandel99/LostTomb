#ifndef PHARAOH_CORE_STATIC_OBJECTS_H
#define PHARAOH_CORE_STATIC_OBJECTS_H

#include <stdint.h>

typedef struct PharaohScenarioPlayerRuntime PharaohScenarioPlayerRuntime;

enum { PHARAOH_EMPIRE_ROUTE_POINTS = 50 };

typedef struct PharaohEmpireRoutePoint {
    int16_t x;
    int16_t y;
    uint8_t segment;
    uint8_t pad;
} PharaohEmpireRoutePoint;

typedef struct PharaohEmpireRoute {
    uint8_t step;
    uint8_t reserved_1[3];
    PharaohEmpireRoutePoint *path;
    PharaohEmpireRoutePoint points[PHARAOH_EMPIRE_ROUTE_POINTS];
    int32_t path_length;
    int32_t path_capacity;
    int16_t first_object;
    int16_t last_object;
    uint8_t kind;
    uint8_t point_count;
    uint8_t in_use;
    uint8_t reserved_2;
} PharaohEmpireRoute;

/* The graphics surface context 0x006DE518. One object serves three native
   roles: the screen fade (0x004D05F0 writes steps, level, jitter and mode),
   the pixel effect 0x004D0650 that consumes them, and the front/back surface
   binding of 0x004D0480 (surfaces, their probed pixels, size and format). */
enum PharaohScreenFadePixelFormat {
    PHARAOH_SCREEN_FADE_FORMAT_UNSUPPORTED = -1,
    PHARAOH_SCREEN_FADE_FORMAT_RGB555 = 0,
    PHARAOH_SCREEN_FADE_FORMAT_RGB565 = 1
};
enum PharaohScreenFadeMode {
    PHARAOH_SCREEN_FADE_MODE_BRIGHTNESS = 0, /* grey at level (+ jitter) */
    PHARAOH_SCREEN_FADE_MODE_NOISE = 1       /* halve and streak */
};
enum PharaohScreenFadePixelSlot {
    PHARAOH_SCREEN_FADE_FRONT_PIXELS = 0,
    PHARAOH_SCREEN_FADE_BACK_PIXELS = 1,
    PHARAOH_SCREEN_FADE_PIXEL_SLOTS = 2
};

typedef struct PharaohScreenFade {
    int32_t steps;        /* remaining effect steps */
    int32_t level;        /* brightness of the brightness mode */
    int32_t width;
    int32_t height;
    int32_t pixel_format; /* PharaohScreenFadePixelFormat */
    int32_t mode;         /* PharaohScreenFadeMode */
    uint8_t jitter;       /* nonzero: random level offset per step */
    uint8_t pad[3];
    void *front_surface;
    void *back_surface;
    uint16_t *pixels[PHARAOH_SCREEN_FADE_PIXEL_SLOTS];
    uint8_t reserved_2[4];
} PharaohScreenFade;

typedef struct PharaohNativeRecord90 {
    uint8_t bytes[0x90];
} PharaohNativeRecord90;

typedef struct PharaohNativeRecord30 {
    uint8_t bytes[0x30];
} PharaohNativeRecord30;

typedef struct PharaohShipPlayerResetRecord {
    uint8_t enabled;
    uint8_t reserved_01[23];
    uint32_t value;
} PharaohShipPlayerResetRecord;

/* Original addresses 0x00445460 and 0x00413E80. */
void pharaoh_empire_route_construct(PharaohEmpireRoute *route);
void pharaoh_screen_fade_initialize(PharaohScreenFade *fade);
void pharaoh_native_noop_00401d30(void *unused_first, void *unused_second);
void pharaoh_native_state_pair_reset_0041df60(
    uint32_t *first, uint32_t *second);
uint32_t pharaoh_native_return_one_00433c80(void);
void pharaoh_native_flag_reset_00452150(uint32_t *flag);
uint8_t pharaoh_native_return_zero_byte_00477f60(void);
uint32_t pharaoh_native_return_zero_0047d350(void);
void pharaoh_native_noop_00489500(void);
void pharaoh_native_flag_zero_004e7e10(uint32_t *flag);
void pharaoh_native_flag_from_byte_004e7e20(
    uint32_t *flag, uint8_t enabled);
void pharaoh_native_fill_ones_00404330(uint32_t values[1140]);
void pharaoh_native_record90_clear_byte_004d3f40(
    PharaohNativeRecord90 records[49], int32_t byte_offset);
void pharaoh_native_record90_set_word_minus_one_004d1840(
    PharaohNativeRecord90 records[49], int32_t word_offset);
void pharaoh_native_record30_set_three_words_minus_one_004d1860(
    PharaohNativeRecord30 records[1000], int32_t word_offset);
void pharaoh_native_building_field_clear_004d4080(
    uint8_t *records, int32_t count, int32_t stride, int32_t byte_offset);
void pharaoh_native_two_words_clear_004d40a0(uint8_t *players);
void pharaoh_native_positive_counters_decrement_004e1850(
    int32_t counters[20]);
void pharaoh_native_ship_records_reset_0046a260(
    PharaohShipPlayerResetRecord records[10]);
void pharaoh_native_pairs_set_minus_one_004de140(int32_t pairs[4][2]);
void pharaoh_native_dwords_set_minus_one_00517a20(
    int32_t values[12996]);
void pharaoh_native_ambient_scores_clear_0053b670(
    uint32_t scores[12], uint32_t *active);
uint32_t pharaoh_native_type_is_supported_005013a0(uint32_t type);
void pharaoh_native_active_counter_decrement_004ea740(
    int32_t active, int32_t *counter);
void pharaoh_native_service_records_decay_0041d6f0(int32_t records[69][32]);
int32_t pharaoh_native_record90_has_ready_004b7590(
    const uint8_t *records, int32_t count);
int32_t pharaoh_native_record90_active_count_004b78f0(
    const uint8_t *records, int32_t count);
int32_t pharaoh_native_record90_nth_active_004b78b0(
    const uint8_t *records, int32_t count, int32_t ordinal);
void pharaoh_native_tables_clear_0040f250(
    uint32_t first[51], uint8_t second[51]);
void pharaoh_native_player_copy_seven_dwords_004d1880(
    PharaohScenarioPlayerRuntime *players, int32_t count);
void pharaoh_native_player_expand_word_tables_004d1a70(PharaohScenarioPlayerRuntime *players);
void pharaoh_native_current_player_block_clear_004d4040(PharaohScenarioPlayerRuntime *player);
void pharaoh_city_houses_reset_demands(PharaohScenarioPlayerRuntime *player);
/* Rows of 30 menu entries at 0x005CF75C (0x00405170). */
int32_t pharaoh_submenu_item_count(const int32_t rows[][30], int32_t row);
int32_t pharaoh_native_three_nonzero_count_004f5020(
    const int32_t values[3]);
uint32_t pharaoh_native_player_milestone_code_004c5190(
    int16_t first, int16_t second, int16_t third);
int32_t pharaoh_gods_ra_adjust_value(int32_t value,
    int16_t first, int16_t second, int16_t third);
void pharaoh_native_large_tables_clear_004b32a0(
    uint32_t first[125000], uint32_t second[500]);
void pharaoh_native_ten_dwords_clear_0046a080(uint32_t values[10]);
int32_t pharaoh_native_undo_contains_004851b0(
    int32_t id, int32_t undo_ready, int32_t mode,
    int32_t count, const int16_t values[525]);
int32_t pharaoh_native_empire_free_slot_00407340(uint8_t *records);
void pharaoh_native_empire_hit_index_update_00442500(
    const uint8_t *in_use, int32_t stride, int32_t *index);
int32_t pharaoh_native_metric_select_004d5ef0(
    int32_t key, const int32_t values[6]);
int32_t pharaoh_native_scenario_state_004ea880(
    uint8_t first_flag, uint8_t second_flag,
    int32_t housing_goal_enabled, int32_t housing_goal_value);

#endif
