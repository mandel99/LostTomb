#ifndef PHARAOH_EDITOR_MAP_DIALOG_ACTION_H
#define PHARAOH_EDITOR_MAP_DIALOG_ACTION_H

#include <stdint.h>

typedef struct PharaohEditorMapDialogContext {
    const uint32_t *button_parameter;       /* 0x00D3B198 */
    uint8_t *window_redraw_requested;       /* 0x00E38DCA */
    uint8_t *current_window_id;             /* 0x00E38DDA */
    char *map_name;                         /* 0x00E37078 */
    void (*normalize_name)(void *user_data, char *name);          /* 0x004CE3A0 */
    /* Applies the "map" extension to the dialog's file name field. */
    void (*set_extension)(void *user_data, const char *extension,
        char *file_name, int32_t length);                          /* 0x004CBEA0 */
    const char *extension;                  /* 0x00576274 */
    char *file_name;                        /* 0x00E38AEC */
    void (*finalize_name)(void *user_data, char *name);           /* 0x004CE3C0 */
    const char *path_prefix;                /* 0x0057626C */
    const uint8_t *dialog_type;             /* 0x00D3B1C0 */
    int32_t (*file_exists)(void *user_data, const char *path);    /* 0x004CE3F0 */
    uint8_t *error_frames;                  /* 0x00D3B1B3 */
    void (*load_scenario)(void *user_data);                       /* 0x004DE600 */
    void (*load_map_metadata)(void *user_data, const char *path); /* 0x004D5520 */
    void *user_data;
} PharaohEditorMapDialogContext;

void pharaoh_editor_map_dialog_action(PharaohEditorMapDialogContext *context);

#endif
