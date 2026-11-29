#ifndef PHARAOH_EDITOR_MAP_DIALOG_ACTION_H
#define PHARAOH_EDITOR_MAP_DIALOG_ACTION_H

#include <stdint.h>

typedef struct PharaohEditorMapDialogContext {
    const uint32_t *button_parameter;
    uint8_t *window_redraw_requested;
    uint8_t *current_window_id;
    char *map_name;
    void (*normalize_name)(void *user_data, char *name);
    void (*prepare_extension)(void *user_data);
    void (*finalize_name)(void *user_data, char *name);
    const char *path_prefix;
    const uint8_t *dialog_type;
    int32_t (*file_exists)(void *user_data, const char *path);
    uint8_t *error_frames;
    void (*load_scenario)(void *user_data);
    void (*load_map_metadata)(void *user_data, const char *path);
    void *user_data;
} PharaohEditorMapDialogContext;

void pharaoh_editor_map_dialog_action(PharaohEditorMapDialogContext *context);

#endif
