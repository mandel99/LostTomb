#include "pharaoh/scenario/scenario_load_map.h"
#include "pharaoh/ui/menu_mode_ids.h"

static void copy_and_append(char *destination, const char *first,
    const char *second)
{
    while ((*destination++ = *first++) != '\0') {}
    --destination;
    while ((*destination++ = *second++) != '\0') {}
}

/* Complete typed translation of Pharaoh.exe 0x004DE600. */
void pharaoh_scenario_load_map(PharaohScenarioLoadMapContext *context)
{
    char path[100];
    uint32_t index;

    context->reset_before_load(context->user_data);
    context->directory_capture(context->user_data, context->directory_buffer);
    context->select_filename(context->user_data, context->filename_source,
        context->selected_filename, 3);
    context->directory_restore(context->user_data, context->directory_buffer);
    copy_and_append(path, context->path_prefix, context->directory_buffer);
    (void)context->load_map_file(context->user_data, path, 0);
    context->directory_capture(context->user_data, context->directory_buffer);
    context->after_file_load(context->user_data);

    for (index = 0; index < 4; ++index)
        context->active_coordinates[index] =
            context->scenario_coordinates[index];
    context->initialize_map_position(context->user_data);

    for (index = 0; index < context->point_count; ++index) {
        int32_t x = *context->map_origin_x + context->point_x[index];
        int32_t y = *context->map_origin_y + context->point_y[index];
        if (context->valid_map_point(context->user_data, x, y) == 0) {
            context->point_x[index] = -1;
            context->point_y[index] = -1;
        }
        x = *context->map_origin_x + context->point_x[index];
        y = *context->map_origin_y + context->point_y[index];
        if (context->valid_map_point(context->user_data, x, y) == 0) {
            context->point_x[index] = -1;
            context->point_y[index] = -1;
        }
    }

    context->draw_text(context->user_data, 5, context->title,
        24, 280, 0, *context->text_color);
    context->draw_text(context->user_data, 6, context->description,
        500, 400, 0, *context->text_color);
    context->calculate_lookup(context->user_data,
        (int32_t)*context->orientation, 1);

    if (*context->editor_mode == EditorModeMapEditor) {
        context->editor_prepare(context->user_data);
        if (context->editor_bounds[0] != -1 &&
            context->editor_bounds[1] != -1 &&
            context->editor_bounds[2] != -1 &&
            context->editor_bounds[3] != -1) {
            context->editor_center(context->user_data,
                context->editor_bounds[0], context->editor_bounds[1], 1);
        }
    }

    for (index = 0; index < 12; ++index)
        context->final_steps[index](context->user_data);
}
