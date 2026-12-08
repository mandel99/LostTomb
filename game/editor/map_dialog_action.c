#include "pharaoh/editor/map_dialog_action.h"
#include "pharaoh/ui/window_ids.h"

static void copy_and_append(char *destination, const char *first,
    const char *second)
{
    while ((*destination++ = *first++) != '\0') {}
    --destination;
    while ((*destination++ = *second++) != '\0') {}
}

/* Complete typed translation of Pharaoh.exe 0x004099B0. */
void pharaoh_editor_map_dialog_action(PharaohEditorMapDialogContext *context)
{
    char path[100];

    if (*context->button_parameter == 0) {
        *context->window_redraw_requested = 1;
        *context->current_window_id = WindowCity;
        return;
    }
    if (*context->button_parameter != 1) return;

    context->normalize_name(context->user_data, context->map_name);
    context->set_extension(context->user_data, context->extension,
        context->file_name, 3);
    context->finalize_name(context->user_data, context->map_name);
    copy_and_append(path, context->path_prefix, context->map_name);

    if (*context->dialog_type == 1) {
        if (context->file_exists(context->user_data, path) == 0) {
            context->normalize_name(context->user_data, context->map_name);
            *context->error_frames = 100;
            return;
        }
        if (*context->dialog_type == 1) {
            context->load_scenario(context->user_data);
            goto finish;
        }
    }
    context->load_map_metadata(context->user_data, path);

finish:
    context->normalize_name(context->user_data, context->map_name);
    *context->current_window_id = WindowCity;
    *context->window_redraw_requested = 1;
}
