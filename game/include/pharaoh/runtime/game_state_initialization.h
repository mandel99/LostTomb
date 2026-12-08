#ifndef PHARAOH_RUNTIME_GAME_STATE_INITIALIZATION_H
#define PHARAOH_RUNTIME_GAME_STATE_INITIALIZATION_H

#include <stdint.h>

#include "pharaoh/runtime/text_input_state.h"
#include "pharaoh/runtime/city_warning_clear.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/runtime/map_ring.h"
#include "pharaoh/runtime/random_generator.h"

enum {
    PHARAOH_STARTUP_TEXT_FIELD_SCENARIO_NAME = 1,
    PHARAOH_STARTUP_TEXT_FIELD_FILE_DIALOG_NAME = 2,
    PHARAOH_STARTUP_TEXT_FIELD_MAP_NAME = 4,
    PHARAOH_STARTUP_TEXT_FIELD_ENTRY_5 = 5,
    PHARAOH_STARTUP_TEXT_FIELD_ENTRY_6 = 6,
    PHARAOH_STARTUP_TEXT_FIELD_CHEAT = 7
};

/* The eight globals 0x00540B50 clears live at eight native addresses that
   belong to different owners here (the simulation, the saved scene, the
   city view), so each is held as its own cell rather than copied into one
   record. A NULL cell is one the caller does not carry. */
typedef struct PharaohGameStateInitState {
    uint8_t *victory_state;          /* BYTE 0x00E38DD9 */
    int32_t *cell_e38e50;            /* 0x00E38E50 */
    int32_t *cell_e38e54;            /* 0x00E38E54 */
    int32_t *debug_cell_78d7dc;      /* 0x0078D7DC */
    int32_t *debug_cell_78d7d8;      /* 0x0078D7D8 */
    int32_t *debug_cell_78d7d4;      /* 0x0078D7D4 */
    int32_t *city_view_orientation;  /* 0x00E94E04, then 0x00430530(0, 1) */
    int32_t *map_view_orientation;   /* 0x00BCA2E0 */
    /* The saved camera 0x004DE080 clamps. NULL when the caller keeps one
       camera: the start position then goes to the view camera. */
    int32_t *saved_camera_x;         /* 0x00BCA2BC */
    int32_t *saved_camera_y;         /* 0x00BCA2C0 */
} PharaohGameStateInitState;

typedef struct PharaohGameStateInitTextBuffers {
    char *field_1_buffer;
    char *file_dialog_name;
    char *scenario_map_name;
    char *field_5_buffer;
    char *field_6_buffer;
    char *cheat_input_text;
} PharaohGameStateInitTextBuffers;

typedef struct PharaohGameStateInitContext {
    const PharaohGameStateInitState *state;
    const PharaohGameStateInitTextBuffers *text_buffers;
    PharaohTextInputState *text_input_state;
    const PharaohCityWarningClearContext *city_warning_clear;
    const PharaohMapRingInitContext *map_ring;
    PharaohCityViewContext *city_view;
    const PharaohRandomGeneratorContext *random_generator;
    int32_t viewport_mode;
    uint32_t text_format_primary;
    uint32_t text_format_secondary;
} PharaohGameStateInitContext;

void pharaoh_game_state_initialize(const PharaohGameStateInitContext *context);

#endif
