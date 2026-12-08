#include "pharaoh/runtime/game_state_initialization.h"

enum {
    PHARAOH_STARTUP_FIELD_1_MAX_LENGTH = 31,
    PHARAOH_STARTUP_FIELD_1_WIDTH = 104,
    PHARAOH_STARTUP_DIALOG_MAX_LENGTH = 32,
    PHARAOH_STARTUP_DIALOG_WIDTH = 280,
    PHARAOH_STARTUP_FIELD_5_MAX_LENGTH = 24,
    PHARAOH_STARTUP_FIELD_5_WIDTH = 280,
    PHARAOH_STARTUP_FIELD_6_MAX_LENGTH = 500,
    PHARAOH_STARTUP_FIELD_6_WIDTH = 400,
    PHARAOH_STARTUP_CHEAT_MAX_LENGTH = 256,
    PHARAOH_STARTUP_CHEAT_WIDTH = 280
};

/* Complete C translation of Pharaoh.exe 0x00540B50. Its children are
   0x00481F20 (map ring offsets), 0x00430530, 0x004DDEC0 or 0x004DDF20 by
   0x00F53F78 (viewport without or with the sidebar), 0x004DDF90, 0x004DE080,
   0x004CDD60 (random pool), six 0x004CC560 text fields and 0x004E2AB0
   (city warnings). Startup 0x00413ED0 and the new-game setup 0x00540A10
   both call it. */
void pharaoh_game_state_initialize(const PharaohGameStateInitContext *c)
{
    const PharaohGameStateInitState *const state = c->state;

    if (state->victory_state != NULL) *state->victory_state = 0;
    if (state->cell_e38e50 != NULL) *state->cell_e38e50 = 0;
    if (state->cell_e38e54 != NULL) *state->cell_e38e54 = 0;
    if (state->debug_cell_78d7dc != NULL) *state->debug_cell_78d7dc = 0;
    if (state->debug_cell_78d7d8 != NULL) *state->debug_cell_78d7d8 = 0;
    if (state->debug_cell_78d7d4 != NULL) *state->debug_cell_78d7d4 = 0;
    pharaoh_map_ring_initialize(c->map_ring);
    if (state->city_view_orientation != NULL) *state->city_view_orientation = 0;
    pharaoh_city_view_calculate_lookup(c->city_view, 0);

    if (c->viewport_mode == 1) {
        pharaoh_city_view_set_viewport_without_sidebar(c->city_view);
    } else {
        pharaoh_city_view_set_viewport_with_sidebar(c->city_view);
    }

    *(state->saved_camera_x != NULL ? state->saved_camera_x :
        c->city_view->state->camera_x) = 109;
    *(state->saved_camera_y != NULL ? state->saved_camera_y :
        c->city_view->state->camera_y) = 218;
    if (state->map_view_orientation != NULL) *state->map_view_orientation = 0;
    pharaoh_city_view_calculate_map_bounds(c->city_view);
    pharaoh_city_view_check_camera_boundaries(c->city_view);
    pharaoh_random_generator_fill_pool(c->random_generator);
    *c->text_input_state->active_field = 0;

    pharaoh_text_input_field_initialize(c->text_input_state,
        PHARAOH_STARTUP_TEXT_FIELD_SCENARIO_NAME,
        c->text_buffers->field_1_buffer,
        PHARAOH_STARTUP_FIELD_1_MAX_LENGTH,
        PHARAOH_STARTUP_FIELD_1_WIDTH, 1,
        c->text_format_primary);
    pharaoh_text_input_field_initialize(c->text_input_state,
        PHARAOH_STARTUP_TEXT_FIELD_FILE_DIALOG_NAME,
        c->text_buffers->file_dialog_name, PHARAOH_STARTUP_DIALOG_MAX_LENGTH,
        PHARAOH_STARTUP_DIALOG_WIDTH, 1, c->text_format_secondary);
    pharaoh_text_input_field_initialize(c->text_input_state,
        PHARAOH_STARTUP_TEXT_FIELD_MAP_NAME,
        c->text_buffers->scenario_map_name, PHARAOH_STARTUP_DIALOG_MAX_LENGTH,
        PHARAOH_STARTUP_DIALOG_WIDTH, 1, c->text_format_secondary);
    pharaoh_text_input_field_initialize(c->text_input_state,
        PHARAOH_STARTUP_TEXT_FIELD_ENTRY_5,
        c->text_buffers->field_5_buffer,
        PHARAOH_STARTUP_FIELD_5_MAX_LENGTH,
        PHARAOH_STARTUP_FIELD_5_WIDTH, 0, c->text_format_primary);
    pharaoh_text_input_field_initialize(c->text_input_state,
        PHARAOH_STARTUP_TEXT_FIELD_ENTRY_6,
        c->text_buffers->field_6_buffer,
        PHARAOH_STARTUP_FIELD_6_MAX_LENGTH,
        PHARAOH_STARTUP_FIELD_6_WIDTH, 0, c->text_format_primary);
    pharaoh_text_input_field_initialize(c->text_input_state,
        PHARAOH_STARTUP_TEXT_FIELD_CHEAT,
        c->text_buffers->cheat_input_text,
        PHARAOH_STARTUP_CHEAT_MAX_LENGTH,
        PHARAOH_STARTUP_CHEAT_WIDTH, 0, c->text_format_primary);
    pharaoh_city_warning_clear_all(c->city_warning_clear);
}
